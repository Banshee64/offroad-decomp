#include "offroad_scheduler_matching.h"

extern unsigned char D_80105DA8[256];

void func_800489A8(void) {
    register int i __asm__("$3") = 255;
    register unsigned char *p __asm__("$2") = &D_80105DA8[255];
    for (; i >= 0; i--) *p-- = 0;
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
