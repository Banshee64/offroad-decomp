/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    u32 flags;
    u8 unk4[0x54 - 0x4];
    s32 progress;
    u8 unk58[0x64 - 0x58];
    s32 place;
    u8 unk68[0x2F4 - 0x68];
} Record80103BF0; /* 0x2F4 bytes */

extern s32 *D_80106000; /* current scheduler context */
extern s32 D_800903F4, D_80105D84, D_80106010, D_800963B8;
extern s32 D_80101B1C;
extern Record80103BF0 D_80103BF0[];
extern Record80103BF0 *D_80105FA8[];
extern s32 D_8015E5D0;
extern u16 D_800907F8;
extern float D_801067B4;
extern s32 D_8006DA10;
extern s32 D_800D5310[];
extern u32 D_8006D9DC;
extern s32 D_801001C4;
extern s32 D_80103378;
extern s32 D_8006D9C8[];
extern s32 D_8006E278[];
extern s32 D_80097168[];
extern s32 D_80090428, D_8015E5B8;
extern u32 D_80092944, D_80092948, D_8009294C;
extern s32 D_8006E65C;
extern u32 *D_800D5420;
extern void func_80048408(s32, s32);
extern void func_80007894(void);
extern void func_800440E8(s32, s32);
extern float func_80042A30(float);
extern void func_800351B4(void);
extern void func_80035890(void);
extern void func_80043EBC(u32 callback, s32 delay);

#define CTX D_80106000

/* Race-finish task: waits for D_800903F4 (or aborts to func_800351B4 when
   the race was quit), then ranks the remaining racers by place, awards
   each player's score (context word 7, from D_8006E278 by place) and the
   time bonus (word 6), and hands over to func_80035890. */
void func_80035358(void)
{
    s32 i;
    s32 j;
    Record80103BF0 *r;
    float f;

    if (D_800903F4 == 0) {
        if (D_80105D84 != 0 && D_80106010 == 0 && D_800963B8 != 0) {
            for (i = 0; i < D_80101B1C; i++) {
                D_80103BF0[i].flags &= ~0x200;
            }
            D_8015E5D0 = 0;
            func_80043EBC((u32)func_800351B4, 0);
            return;
        }
        func_80043EBC(CTX[1], 1);
        return;
    }
    func_80048408(241, 0);
    func_80048408(174, 0);
    func_80007894();
    func_800440E8(2048, 2049);
    D_801067B4 = 0.1f;
    for (i = D_800907F8; i < D_80101B1C; i++) {
        if (D_80105FA8[i]->flags & 4) {
            continue;
        }
        r = D_80105FA8[i];
        if (D_800907F8 < r->place) {
            for (j = r->place - 1; j >= D_800907F8; j--) {
                D_80105FA8[j]->place++;
                D_80105FA8[j + 1] = D_80105FA8[j];
            }
            D_80105FA8[D_800907F8] = r;
            r->place = D_800907F8;
        }
        D_800907F8++;
    }
    CTX[7] = 0;
    for (j = 0; j < D_8006DA10; j++) {
        if ((D_80103BF0[D_800D5310[j]].flags & 8) || (D_80105D84 != 0 && D_80106010 != 0)) {
            D_8006D9DC |= 0x4000;
            if (D_801001C4 == 1 && D_80103BF0[D_800D5310[j]].place > D_8006D9C8[D_80103378]) {
                CTX[7] = 0;
            } else {
                CTX[7] = D_8006E278[D_80103BF0[D_800D5310[j]].place];
            }
            D_80097168[j] += CTX[7];
            CTX[7] *= 10000;
        } else {
            D_8006D9DC |= 0x200;
        }
    }
    CTX[8] = 300;
    D_8015E5B8 = D_80090428;
    if (D_8006DA10 == 1) {
        f = func_80042A30(((float)D_80092944 * 60.0f + (float)D_80092948 + (float)D_8009294C * 0.01f) * 60.0f);
        f = f * (float)D_80103BF0[D_800D5310[1]].progress;
        if (D_8006E65C != 0) {
            f *= 0.584406853f;
        } else {
            f *= 0.940310657f;
        }
        CTX[6] = f;
        if (D_800D5420 != 0 && (*D_800D5420 & 1)) {
            CTX[8] += 120;
        }
    } else {
        CTX[8] += 120;
    }
    CTX[9] = 0;
    func_80043EBC((u32)func_80035890, 1);
}
