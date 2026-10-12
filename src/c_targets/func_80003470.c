/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct Record80103BF0 Record80103BF0;
struct Record80103BF0 {
    u32 flags;
    u8 unk4[0x18 - 0x4];
    void (*callback)(Record80103BF0 *);
    u8 unk1C[0x24 - 0x1C];
    s32 unk24;
    u8 unk28[0x30 - 0x28];
    s32 timer30;
    u8 unk34[0x2BC - 0x34];
    s32 timer2BC;
    s32 timer2C0;
    u8 unk2C4[0x2D0 - 0x2C4];
    float unk2D0;
    float unk2D4;
    float unk2D8;
    float unk2DC;
    float unk2E0;
    u8 unk2E4[0x2F4 - 0x2E4];
}; /* 0x2F4 bytes */

extern u32 *D_80106000; /* current scheduler context */
extern s32 D_800969AC;
extern s32 D_80105FFC;
extern float D_80105EA8;
extern s32 D_80101B1C;
extern s32 D_80101B28;
extern Record80103BF0 D_80103BF0[];
extern void func_80002E64(void);
extern void func_80000470(Record80103BF0 *);
extern void func_80043EBC(u32 callback, s32 delay);

/* Per-frame racer task: after func_80002E64, set the frame step
   D_80105FFC (ticks, capped at 4) and D_80105EA8 = 1, then for every
   record run down its timers (word 0x30 only once D_80101B28 is set,
   clearing flags 0xC00000 when it expires; word 0x2BC adjusts four
   floats on expiry; word 0x2C0), clear flag 0x2000, call func_80000470
   and the record's callback (unless flag 0x40000000), and zero word 0x24
   for flag 0x200 records. */
void func_80003470(void)
{
    s32 i;
    Record80103BF0 *rec;

    func_80002E64();
    D_80105FFC = D_800969AC;
    D_80105EA8 = 1.0f;
    if (D_800969AC > 4) {
        D_80105FFC = 4;
    }
    for (i = 0; i < D_80101B1C; i++) {
        rec = &D_80103BF0[i];
        if (D_80101B28 != 0 && rec->timer30 != 0) {
            rec->timer30 -= D_800969AC;
            if (rec->timer30 < 0) {
                rec->timer30 = 0;
            }
        }
        if ((rec->flags & 0xC00000) && rec->timer30 == 0) {
            rec->flags &= ~0xC00000;
        }
        rec->flags &= ~0x2000;
        if (rec->timer2BC != 0) {
            rec->timer2BC -= D_800969AC;
            if (rec->timer2BC <= 0) {
                rec->timer2BC = 0;
                rec->unk2D8 -= 0.67f;
                rec->unk2D0 -= 0.3f;
                rec->unk2DC += 0.15f;
                rec->unk2D4 = rec->unk2E0;
            }
        }
        if (rec->timer2C0 != 0) {
            rec->timer2C0 -= D_800969AC;
            if (rec->timer2C0 < 0) {
                rec->timer2C0 = 0;
            }
        }
        func_80000470(rec);
        if (!(rec->flags & 0x40000000) && rec->callback != 0) {
            rec->callback(rec);
        }
        if (rec->flags & 0x200) {
            rec->unk24 = 0;
        }
    }
    func_80043EBC(D_80106000[1], 1);
}
