#include "offroad_scheduler_matching.h"

/* The retail temporary is t9; retaining it also preserves the jr delay slot. */
void __osPopThread(void **address) {
    register void *next __asm__("$25") = *(void **)*address;
    *address = next;
}
