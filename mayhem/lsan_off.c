/* Leaks are not the bug class we fuzz for (SPEC §6.2 item 15): turn LeakSanitizer off at build time. */
int __lsan_is_turned_off(void) { return 1; }
