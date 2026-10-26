/* Smoothing of D_800D52E4 from the flagged racer's place (392 bytes).
 * Matching notes:
 * - The places table is D_80105FA8, indexed from 0 (D_80105FA8[i] in the
 *   loop, [0], [1], [n - 1], [n - 2] after it), as in func_800011E4 and
 *   func_800028EC. Read with a 1-based D_80105FA4 view, CSE anchors the
 *   post-loop accesses on &D_80105FA4[1]; with D_80105FA8, `last =
 *   D_80105FA8[n - 1]` is expanded first and its address
 *   (const (plus D_80105FA8 -4)) becomes the anchor (retail's la 0x80105FA4,
 *   lw 4/8). A CONST anchor is not folded back by cse2, a SYMBOL_REF one is.
 * - The frame's `vars= 16` comes from two phantom pseudos (combine's
 *   `(use reg)` at a CODE_LABEL; see the m2c notes). */
/* kmc-flags: -g */
#include "offroad_types.h"
extern s16 D_8006BFC6;
extern s32 D_80102210;
extern s32 D_801067D0;
extern s32 D_80101B1C;       /* racer count */
extern s32 *D_80105FA8[];    /* racers by place */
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
        s32 *first;
        s32 *last;
        s32 i;
        float t;

        for (i = 0; i < D_80101B1C; i++) {
            flagged = D_80105FA8[i];
            if (flagged[0] & 1) {
                break;
            }
        }
        last = D_80105FA8[D_80101B1C - 1];
        first = D_80105FA8[0];
        front = first;
        back = last;
        if (flagged[25] == 0) {
            front = D_80105FA8[1];
        } else if (flagged[25] >= D_80101B1C - 1) {
            back = D_80105FA8[D_80101B1C - 2];
        }
        t = func_80042A30((float)front[21] - (float)back[21] + 6400.0f);
        t *= (float)flagged[21] - ((float)back[21] + 3200.0f);
        D_800D52E4 = D_800D52E4 * 0.5f + (D_800907E8 + t * D_8012C24C) * 0.5f;
    } else {
        D_800D52E4 = 1.0f;
    }
}
