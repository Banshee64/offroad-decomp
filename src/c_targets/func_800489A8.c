/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"

extern unsigned char D_80105DA8[256];

void func_800489A8(void) {
    int i = 255;
    unsigned char *p = &D_80105DA8[255];
    for (; i >= 0; i--) *p-- = 0;
}
