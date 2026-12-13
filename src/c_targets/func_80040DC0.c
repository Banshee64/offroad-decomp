/* kmc-flags: -g */
#include "offroad_types.h"

/* Unnamed pair words: D0/D8 are copied to D4/DC here and in GameStateInit
   (which clears D4/DC first); nothing else reads them. */
extern u32 D_8006EBD0, D_8006EBD4, D_8006EBD8, D_8006EBDC;

void func_80040DC0(void) {
    u32 primary = D_8006EBD4;
    u32 secondary = D_8006EBDC;
    D_8006EBD0 = primary;
    D_8006EBD8 = secondary;
}
