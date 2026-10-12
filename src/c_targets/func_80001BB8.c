/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    u32 flags;
    u8 unk4[4];
    s32 unk8;
    u8 unkC[8];
    u32 unk14;
    u32 unk18;
    u32 unk1C;
    u8 unk20[8];
    float unk28;
    u8 unk2C[4];
    s32 unk30;
    u8 unk34[0x2F4 - 0x34];
} Record80103BF0; /* 0x2F4 bytes */

extern Record80103BF0 D_80103BF0[];
extern s32 D_80101B1C;
extern s32 D_80101D54;
extern float D_800903E0;
extern void func_80002DF0(void);
extern void func_8001ADA4(void);
extern void func_80001830(void);
extern void func_80019A00(void);

void func_80001BB8(void)
{
    s32 i;

    func_80002DF0();
    D_80101D54 = 300;
    for (i = 0; i < D_80101B1C; i++) {
        Record80103BF0 *record = &D_80103BF0[i];

        record->unk14 = (u32)func_8001ADA4;
        if (!(record->flags & 1)) {
            record->unk1C = (u32)func_80001830;
            record->unk18 = 0;
            record->unk30 = (D_800903E0 + 1.0f) * 0.5f * (float)(record->unk8 * 60 + 180);
        } else {
            record->unk1C = (u32)func_80019A00;
            record->unk18 = (u32)func_80019A00;
            record->unk30 = 300;
        }
        record->unk28 = 1.0f;
    }
}
