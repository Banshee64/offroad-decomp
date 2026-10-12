/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    u8 unk0[8];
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
extern s16 D_8006BFC6;
extern s32 D_80102210;
extern void func_8001D390(void);
extern void func_80001830(void);

void func_80001B10(void)
{
    s32 i;

    for (i = 0; i < D_80101B1C; i++) {
        Record80103BF0 *record = &D_80103BF0[i];

        record->unk14 = (u32)func_8001D390;
        record->unk1C = (u32)func_80001830;
        record->unk18 = (u32)func_80001830;
        record->unk28 = 1.0f;
        if (D_8006BFC6 != 0 && D_80102210 == 1) {
            record->unk30 = 420;
        } else {
            record->unk30 = record->unk8 * 60;
        }
    }
}
