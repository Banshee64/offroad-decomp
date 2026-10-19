/* Parked non-matching draft (2026-10-18): asm_diff 20 (from 255). The
 * initial front/back values go through first/last copies and the stack pad
 * is gone. Left: retail anchors the post-loop table accesses on
 * D_80105FA4 itself (lw 4(v1)); this draft anchors on &D_80105FA4[1].
 * 2026-10-19: the frame's `vars= 16` comes from two phantom pseudos: combine
 * inserts `(use reg)` when a REG_DEAD note it moves hits a CODE_LABEL
 * (combine.c distribute_notes), the pseudo stays on global's list with no
 * hard reg and reload gives it an 8-byte slot. Here they are a loop
 * temporary and the address of `last`. A pointer `r = D_80105FA4` after the
 * loop gives the sym anchor, but cse2 folds r[1]/r[2] back to constant
 * addresses (r is a known constant in that block), or the frame loses a
 * phantom (40 instead of 48). */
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
        s32 *first;
        s32 *last;
        s32 i;
        float t;

        for (i = 0; i < D_80101B1C; i++) {
            flagged = D_80105FA4[i + 1];
            if (flagged[0] & 1) {
                break;
            }
        }
        first = D_80105FA4[1];
        last = D_80105FA4[D_80101B1C];
        front = first;
        back = last;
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
