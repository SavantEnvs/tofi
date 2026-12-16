#!/usr/bin/env bash
# mayhem/build.sh — build tofi's fuzz harnesses (sanitized) and its TAP unit tests (normal flags).
# Runs as `mayhem` in /mayhem; CC/CXX/SANITIZER_FLAGS/LIB_FUZZING_ENGINE/STANDALONE_FUZZ_MAIN come from the base.
# Re-runnable and offline: meson only configures once per build dir, and nothing is fetched.
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH

: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${STANDALONE_FUZZ_MAIN:=/opt/mayhem/StandaloneFuzzTargetMain.c}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
export CC CXX

cd "${SRC:-/mayhem}"
SRCDIR="$PWD"
# Both build dirs live under mayhem/build/, which upstream's .gitignore (`build/`) already ignores.
FUZZ_BUILD="$SRCDIR/mayhem/build/fuzz"
TEST_BUILD="$SRCDIR/mayhem/build/test"
OUT="$SRCDIR/mayhem/build/bin"
mkdir -p "$OUT"

# Project + harness compile flags. -fsanitize=fuzzer-no-link gives the project code SanitizerCoverage
# (the fuzzer link alone only instruments nothing).
FUZZ_CFLAGS="-O1 $SANITIZER_FLAGS -fsanitize=fuzzer-no-link $DEBUG_FLAGS"

# 1) The project itself, instrumented: meson builds every common_sources object (and the generated
#    Wayland protocol code) as part of the `tofi` executable; the harnesses link those objects minus main.c.
if [ ! -f "$FUZZ_BUILD/build.ninja" ]; then
  CFLAGS="$FUZZ_CFLAGS" LDFLAGS="$SANITIZER_FLAGS" \
    meson setup "$FUZZ_BUILD" "$SRCDIR" -Dbuildtype=plain -Db_lto=false -Db_pie=false -Dman-pages=disabled
fi
ninja -C "$FUZZ_BUILD" -j"$MAYHEM_JOBS" tofi

# One UBSan check relaxed, for src/string_vec.c only: its bsearch() calls (string_vec_find_sorted /
# string_ref_vec_find_sorted) pass a `char **` key that cmpstringp() reads as a `struct scored_string *`
# (upstream UB, though only the leading pointer member is read). UBSan's object-size check fires on that
# for every .desktop entry with OnlyShowIn/NotShowIn. That one object is recompiled with meson's own
# command plus -fno-sanitize=object-size and replaces meson's object in the harness links; every other
# file keeps the check, and ASan still checks real bounds everywhere.
SV_OBJ="$OUT/src_string_vec.objsize-off.o"
SV_CMD="$(ninja -C "$FUZZ_BUILD" -t commands tofi.p/src_string_vec.c.o | tail -n 1)"
SV_CMD="${SV_CMD//tofi.p\/src_string_vec.c.o/$SV_OBJ}"
(cd "$FUZZ_BUILD" && eval "$SV_CMD -fno-sanitize=object-size")

mapfile -t OBJS < <(find "$FUZZ_BUILD/tofi.p" -name '*.o' ! -name 'src_main.c.o' ! -name 'src_string_vec.c.o' | sort)
OBJS+=("$SV_OBJ")
PKGS="freetype2 harfbuzz cairo pangocairo wayland-client xkbcommon glib-2.0 gio-unix-2.0"
read -r -a DEP_CFLAGS <<<"$(pkg-config --cflags $PKGS)"
read -r -a DEP_LIBS <<<"$(pkg-config --libs $PKGS)"

$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c "$SRCDIR/mayhem/lsan_off.c" -o "$OUT/lsan_off.o"
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c "$STANDALONE_FUZZ_MAIN" -o "$OUT/standalone_main.o"

# 2) Each harness twice: libFuzzer binary and a run-once -standalone reproducer, both in /mayhem.
for h in fuzz_config fuzz_entries fuzz_history fuzz_drun_cache fuzz_desktop_file fuzz_drun_print; do
  $CC -std=c2x -D_GNU_SOURCE $FUZZ_CFLAGS -I"$SRCDIR/src" -I"$FUZZ_BUILD" "${DEP_CFLAGS[@]}" \
    -c "$SRCDIR/mayhem/harnesses/$h.c" -o "$OUT/$h.o"
  $CC $SANITIZER_FLAGS $DEBUG_FLAGS $LIB_FUZZING_ENGINE "$OUT/$h.o" "${OBJS[@]}" "$OUT/lsan_off.o" \
    "${DEP_LIBS[@]}" -lm -lrt -o "$SRCDIR/$h"
  $CC $SANITIZER_FLAGS $DEBUG_FLAGS "$OUT/standalone_main.o" "$OUT/$h.o" "${OBJS[@]}" "$OUT/lsan_off.o" \
    "${DEP_LIBS[@]}" -lm -lrt -o "$SRCDIR/$h-standalone"
done

# 3) Upstream's own TAP tests (test/config, test/utf8) with the project's normal flags.
if [ ! -f "$TEST_BUILD/build.ninja" ]; then
  env -u CFLAGS -u LDFLAGS CFLAGS="$COVERAGE_FLAGS" LDFLAGS="$COVERAGE_FLAGS" \
    meson setup "$TEST_BUILD" "$SRCDIR" -Dbuildtype=release -Db_lto=false -Dman-pages=disabled
fi
ninja -C "$TEST_BUILD" -j"$MAYHEM_JOBS" test/config test/utf8
