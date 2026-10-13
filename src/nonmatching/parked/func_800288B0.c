/* Parked non-matching draft (2026-10-12): asm_diff penalty 4475.
 * Remaining: retail computes two adjustments branch-free (slt/negu/and);
 * GCC turns the equivalent C back into branches here. */
/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80106000; /* current scheduler context */
extern u8 *D_80100100;
extern s32 D_80102324;
extern s32 D_800969AC;
extern s32 D_80101B28;
extern s32 D_8012C594;
extern float *D_8007F8A8; /* 3x4 matrix */
extern float func_8004239C(s32, float *);
extern void func_80043FBC(s32, s32);
extern void func_800475D4(s32, u8, float);
extern void func_8002AADC(u32 *);
extern void func_800433A4(u32 *, float *);

/* Thread for an object launched past the camera: places it 12800 units
   back along its heading, waits for D_80101B28, plays sound 84, then flies
   it 195.56 units per tick (distance in context word 6), banking and
   turning by 0xB60B61 per tick once past 35200 (bank in context word 7,
   direction by D_8012C594), until 80000, then hands it to func_8002AADC. */
void func_800288B0(void)
{
    u32 *ctx = D_80106000;
    u32 *obj;
    float c;
    float s;
    float step;
    float d;
    s32 k;
    s32 bank;
    s32 roll;
    s32 turn;
    s32 cur;
    s32 yaw;

    ctx[7] = 0;
    ctx[6] = 0;
    obj = (u32 *)ctx[5];
    ((float *)obj)[14] -= (float)D_80102324 - *(float *)(D_80100100 + 0x44);
    s = func_8004239C(obj[16], &c);
    ((float *)obj)[12] -= s * 12800.0f;
    c *= 12800.0f;
    ((float *)obj)[14] -= c;
    obj[5] &= ~0x11;
    do {
        func_80043FBC(0, 1);
    } while (D_80101B28 == 0);
    func_800475D4(84, 224, 1.0f);
    goto start;
fly:
    func_80043FBC(0, 1);
start:
    if ((float)(s32)ctx[6] >= 80000.0f) {
        func_8002AADC(obj);
        return;
    }
    step = (float)D_800969AC * 195.559998f;
    d = (float)(s32)ctx[6] + step;
    bank = ctx[7];
    k = D_800969AC - 1;
    ctx[6] = (s32)d;
    if (!(d < 35200.0f)) {
    turning:
        roll = 0;
        cur = obj[17];
        if (bank <= 0x4000001A) {
            yaw = obj[15];
            turn = 0xB60B61;
            if (D_8012C594 == 4) {
                turn = -0xB60B61;
                roll = (-(cur > (s32)0xD5555544) & turn) + cur;
            } else {
                roll = ((cur > 0x2AAAAABB) ? 0 : 0xB60B61) + cur;
            }
            bank += 0xB60B61;
            obj[15] = (-(yaw <= 0x11C71C78) & 0xB60B61) + yaw;
            obj[16] += turn;
        } else if (D_8012C594 == 4) {
            if (cur < 0) {
                roll = cur + 0xB60B61;
            }
        } else if (cur > 0) {
            roll = cur - 0xB60B61;
        }
        obj[17] = roll;
        if (--k >= 0) {
            goto turning;
        }
        ctx[7] = bank;
    }
    func_800433A4(obj + 15, D_8007F8A8);
    ((float *)obj)[12] += D_8007F8A8[2] * step;
    ((float *)obj)[13] += D_8007F8A8[6] * step;
    ((float *)obj)[14] += D_8007F8A8[10] * step;
    goto fly;
}
