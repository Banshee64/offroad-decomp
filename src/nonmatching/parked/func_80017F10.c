/* Parked non-matching draft (2026-10-12): asm_diff penalty 315.
 * Only the return-0 layout differs: retail keeps separate j-end blocks for
 * the mask check and for the mode/distance failure; GCC merges them here.
 * 2026-10-19: the merge is jump2 cross-jumping (jump.c find_cross_jump):
 * the fail block is [label][v0=0][j end]; matching its v0=0 against the
 * mask block's and then hitting the label drops `minimum` to 0, so fail is
 * redirected into the mask block. A `goto fail` from the mask test keeps
 * the fail block and gives retail's tail (bc1t over it) but inverts the
 * mask test to beqz. Retail needs the two v0=0 insns to differ in RTL at
 * jump2, or an active insn between the mask bnez and its jump; no natural
 * source found (returns via variables, if/else layouts, gotos to end). */
/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    u8 unk0[0x50];
    s32 progress;
    u8 unk54[0x2F4 - 0x54];
} Record80103BF0; /* 0x2F4 bytes */

typedef struct {
    u8 unk0[0x10];
    u32 *target;
    u8 unk14[0x50 - 0x14];
    s32 progress;
} Emitter;

extern Record80103BF0 D_80103BF0[];
extern s32 D_800D5310[];
extern s32 D_80102210;
extern s32 D_8006DA10;
extern u32 D_8007F95C;
extern u32 *D_80105F18[];
extern s32 D_8010227C[];
extern void func_800475FC(s32, u8, float);
extern void func_800475D4(s32, u8, float);

/* In mode 3, for an emitter whose target is flagged in D_8007F95C: if the
   target is a player's object, play sound `a` at full volume (level lowered
   by 8 or 16 for D_8010227C kinds 1 and 2); otherwise play it when the
   emitter's progress (0x50) is within reach of the nearest player
   (distances behind count double, plus 1920, up to 9600), fading with
   distance. Returns 1 when a sound was started. */
s32 func_80017F10(s32 a, Emitter *e, s32 level)
{
    u32 *target = e->target;
    s32 found;
    s32 i;
    float d;
    float d2;
    float t;

    if (D_80102210 != 3) {
        goto fail;
    }
    if (!(target[5] & D_8007F95C)) {
        return 0;
    }
    found = -1;
    for (i = 0; i < D_8006DA10; i++) {
        if (target == D_80105F18[i]) {
            found = i;
            break;
        }
    }
    if (found != -1) {
        if (D_8010227C[found] == 2) {
            level -= 16;
        } else if (D_8010227C[found] == 1) {
            level -= 8;
        }
        func_800475FC(a, level, 1.0f);
        return 1;
    }
    d = (float)(e->progress - D_80103BF0[D_800D5310[0]].progress);
    if (D_8006DA10 == 2) {
        d2 = (float)(e->progress - D_80103BF0[D_800D5310[1]].progress);
        if (d < d2) {
            d2 = d;
        }
        d = d2;
    }
    t = d;
    if (t < 0.0f) {
        t *= -2.0f;
    }
    t += 1920.0f;
    if (!(t <= 9600.0f)) {
    fail:
        return 0;
    }
    t *= 1.04166669e-4f;
    func_800475D4(a, level - (s32)(t * 224.0f), (1.0f - t) * 0.8f + 0.2f);
    return 1;
}
