/* kmc-flags: -g */
#include "offroad_types.h"

extern u32 D_8006EBD0, D_8006EBD4, D_8006EBD8, D_8006EBDC;

void func_80040DC0(void) {
    u32 primary = D_8006EBD4;
    u32 secondary = D_8006EBDC;
    D_8006EBD0 = primary;
    D_8006EBD8 = secondary;
}
