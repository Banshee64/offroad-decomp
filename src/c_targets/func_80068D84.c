#include "offroad_scheduler_matching.h"

/* The retail temporary is t9; retaining it also preserves the jr delay slot. */
void func_80068D84(void **address) {
    register void *next __asm__("$25") = *(void **)*address;
    *address = next;
}
