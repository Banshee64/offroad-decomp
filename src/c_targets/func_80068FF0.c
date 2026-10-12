#include "offroad_types.h"

/* __osSetCompare: write the R4300 Compare register. */
void func_80068FF0(u32 value) {
    __asm__ volatile("mtc0 %0, $11" : : "r"(value));
}
