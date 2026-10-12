/* Parked non-matching draft (2026-10-12): asm_diff penalty 165.
 * Only difference: GCC splits the 0xBFFFFFFF mask and dbr moves its lui
 * into the bne delay slot; retail leaves a nop and loads the mask after
 * the first lw. */
/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    u32 flags;
    u8 unk4[0x14 - 0x4];
    void (*update)(void);
    s32 unk18;
    s32 unk1C;
    u8 unk20[0xD8 - 0x20];
    s32 unkD8;
    u8 unkDC[0x2C8 - 0xDC];
    s32 unk2C8;
    u8 unk2CC[0x2F4 - 0x2CC];
} Record80103BF0; /* 0x2F4 bytes */

extern s32 *D_80106000; /* current scheduler context */
extern s32 D_800969AC;
extern s32 D_80101B1C;
extern s32 D_800D5310[];
extern Record80103BF0 D_80103BF0[];
extern u32 D_800903BC[];
extern u32 D_8006D068;
extern s32 D_800904BC;
extern float D_801067B4;
extern void func_80019F80(Record80103BF0 *);
extern void func_8001ADA4(void);
extern void func_8001D390(void);
extern void func_80043EBC(u32 callback, s32 delay);

/* Scheduler task counting down context word 7. Each time the step timer
   (word 6) runs out, it processes record index word 5 and moves on to the
   previous one: unflagged records among the last four get flag 0x400000
   (the last two also bump word 0x2C8 via func_80019F80), reaching index
   D_800D5310 toggles bit 30 in three globals, and records still on
   func_8001ADA4 switch to func_8001D390. Fades D_801067B4 in by 0.1 per
   tick; when the countdown ends, clears it and D_800904BC and stops. */
void func_80036FAC(void)
{
    Record80103BF0 *rec;
    s32 i;

    if (D_80106000[7] > 0) {
        D_80106000[7] -= D_800969AC;
        D_80106000[6] -= D_800969AC;
        if (D_80106000[6] <= 0 && (i = D_80106000[5]) >= 0) {
            rec = &D_80103BF0[i];
            if (!(rec->flags & 1) && i >= D_80101B1C - 4) {
                rec->flags |= 0x400000;
                if (D_80106000[5] >= D_80101B1C - 2) {
                    rec->unk2C8++;
                    func_80019F80(rec);
                }
            }
            if (D_80106000[5]-- == D_800D5310[0]) {
                D_800903BC[0] &= ~0x40000000;
                D_8006D068 |= 0x40000000;
                D_800903BC[1] &= ~0x40000000;
            }
            rec->unk18 = rec->unk1C;
            if (rec->update == func_8001ADA4) {
                rec->unkD8 = 0;
                rec->update = func_8001D390;
            }
            D_80106000[6] += 2;
        }
        D_801067B4 += 0.1f;
        if (D_801067B4 > 1.0f) {
            D_801067B4 = 1.0f;
        }
        func_80043EBC(D_80106000[1], 1);
    } else {
        D_800904BC = 0;
        D_801067B4 = 0.0f;
        func_80043EBC(D_80106000[1], -1);
    }
}
