/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    u8 unk0[0x54];
    s32 progress;
    u8 unk58[0x2F4 - 0x58];
} Record80103BF0; /* 0x2F4 bytes */

extern Record80103BF0 D_80103BF0[];
extern s32 D_800D5310[];
extern s32 D_80102210;
extern s32 D_8006DA10;
extern u32 D_8007F95C;
extern void func_800475D4(s32, u8, float);

/* In mode 3, for an object flagged in D_8007F95C, play sound `a` when its
   progress (word 8) is within 9600 of the nearest player; distances behind
   the player count triple. Level and volume fall off with distance. The
   shared `fail` label reproduces the retail branch layout. */
s32 func_80018238(s32 a, u32 *object, s32 level)
{
    float d;
    float d2;
    float t;

    if (D_80102210 != 3) {
        goto fail;
    }
    if (!(object[5] & D_8007F95C)) {
        return 0;
    }
    d = (float)((s32)object[8] - D_80103BF0[D_800D5310[0]].progress);
    if (D_8006DA10 == 2) {
        d2 = (float)((s32)object[8] - D_80103BF0[D_800D5310[1]].progress);
        if (d < d2) {
            d2 = d;
        }
        d = d2;
    }
    t = d;
    if (t < 0.0f) {
        t *= -3.0f;
    }
    if (!(t < 9600.0f)) {
    fail:
        return 0;
    }
    t *= 1.04166669e-4f;
    func_800475D4(a, level - (s32)(t * 224.0f), (1.0f - t) * 0.75f + 0.25f);
    return 1;
}
