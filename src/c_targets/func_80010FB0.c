/* kmc-flags: -g */
#include "offroad_types.h"

extern u8 D_80103338[4][10];
/* volatile: retail stores [1] and reads it back for [0]. */
extern volatile u8 D_80096134[2];
extern u32 D_80097120, D_80097124;
extern volatile u32 D_8006D008; /* volatile, as in func_80034A08: the store stays last */

void func_80010FB0(void) {
    int i;

    for (i = 0; i < 4; i++) {
        D_80103338[i][0] = 15;
        D_80103338[i][1] = 13;
        D_80103338[i][2] = 2;
        D_80103338[i][3] = 0;
        D_80103338[i][4] = 1;
        D_80103338[i][5] = 6;
        D_80103338[i][6] = 8;
        D_80103338[i][7] = 5;
        D_80103338[i][8] = 7;
        D_80103338[i][9] = 4;
    }
    D_80096134[1] = 4;
    D_80097124 = 0x00400000;
    D_80097120 = 0x00400000;
    D_80096134[0] = D_80096134[1];
    D_8006D008 = 0;
}

/* Adjacent return-only entry; boundary ownership still needs review. */
void func_800110A8(void) {}
