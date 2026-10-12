/* Parked non-matching draft (2026-10-12): asm_diff penalty 255.
 * See notes/cmatch/m2c-g-sweep-20261012.md for what is known. */
/* kmc-flags: -g */
#include "offroad_types.h"
extern s16 D_8006BFC6;
extern s32 D_80102210;
extern s32 D_801067D0;
extern s32 D_80101B1C;       /* racer count */
extern s32 *D_80105FA4[];    /* racers by place; [0] unused */
extern float D_800907E8;
extern float D_8012C24C;
extern float D_800D52E4;
extern float func_80042A30(float);

/* Smooth D_800D52E4 toward D_800907E8 plus a term from where the racer with
   flag bit 0 sits between the leader and the last-placed racer (values at
   word 21); outside mode 3 it is 1.0. */
void func_80002E64(void)
{
    if (D_8006BFC6 == 0 && D_80102210 == 3 && D_801067D0 == 0) {
        s32 *flagged;
        s32 *front;
        s32 *back;
        s32 i;
        float t;
        s32 unused[2];

        for (i = 0; i < D_80101B1C; i++) {
            flagged = D_80105FA4[i + 1];
            if (flagged[0] & 1) {
                break;
            }
        }
        front = D_80105FA4[1];
        back = D_80105FA4[D_80101B1C];
        if (flagged[25] == 0) {
            front = D_80105FA4[2];
        } else if (flagged[25] >= D_80101B1C - 1) {
            back = D_80105FA4[D_80101B1C - 1];
        }
        t = func_80042A30((float)front[21] - (float)back[21] + 6400.0f);
        t *= (float)flagged[21] - ((float)back[21] + 3200.0f);
        D_800D52E4 = D_800D52E4 * 0.5f + (D_800907E8 + t * D_8012C24C) * 0.5f;
    } else {
        D_800D52E4 = 1.0f;
    }
}
