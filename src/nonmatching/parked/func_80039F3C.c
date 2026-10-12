/* Parked non-matching draft (2026-10-12): asm_diff penalty 60.
 * Only difference: retail schedules d += 298 between the flags load and
 * the andi, so the beqz delay slot gets x + 48; here gas moves the add
 * into the slot. */
/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    u32 flags;
    u8 unk4[0xC - 0x4];
    s32 unkC;
    u8 unk10[0x54 - 0x10];
    s32 progress;
    u8 unk58[0x5C - 0x58];
    float lateral;
    u8 unk60[0x2F4 - 0x60];
} Record80103BF0; /* 0x2F4 bytes */

extern u32 D_80100130; /* text flags */
typedef struct {
    u32 flags;
    u32 image;
} QuadCommand;

extern QuadCommand D_800969F0;
extern float D_8006D9A8; /* text scale */
extern u32 D_800928E0;
extern s32 D_80101B1C;
extern Record80103BF0 D_80103BF0[];
extern void func_8002FB10(s32);
extern void func_8003A120(s32, s32, s32, s32, s32);
extern void func_8003048C(s32, s32, signed char);

/* Draw the progress strip: a background box, then one marker per record
   placed by its progress relative to `self` (within 16384 ahead or 32768
   behind, scaled differently each way) and its lateral offset (float
   0x5C). Records flagged 2 get a fixed marker; records flagged 1 are
   drawn with func_8003048C using colour 52 - word 0xC. */
void func_80039F3C(s32 unused, Record80103BF0 *self)
{
    s32 i;
    s32 d;
    s32 x;
    Record80103BF0 *rec;

    func_8002FB10(1);
    D_800969F0.image = 0;
    D_80100130 |= 0xC;
    D_8006D9A8 = 0.6875f;
    func_8003A120(0, 16, 256, 64, 128);
    D_800969F0.image = D_800928E0 + 288;
    for (i = 0; i < D_80101B1C; i++) {
        rec = &D_80103BF0[i];
        if (rec->flags & 2) {
            func_8003A120(8, 45, 295, 6, 6);
            continue;
        }
        d = rec->progress - self->progress;
        if (d >= 0) {
            if (d > 16384) {
                continue;
            }
            d = (float)d * -0.00238037109f;
        } else {
            if (d < -32768) {
                continue;
            }
            d = (float)d * -0.00253295898f;
        }
        x = (s32)((rec->lateral - self->lateral) * 29.0f);
        d += 298;
        if (rec->flags & 1) {
            func_8003048C(x + 48, d, 52 - rec->unkC);
        } else {
            func_8003A120(13, x + 45, d - 3, 6, 6);
        }
    }
    func_8002FB10(0);
}
