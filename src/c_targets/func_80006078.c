/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    s32 value;
    s32 unk4;
    s32 unk8;
    float unkC;
    float unk10;
    float unk14;
    float unk18;
    float unk1C;
    float unk20;
    float unk24;
    float unk28;
} Record80102288; /* 44 bytes */

typedef struct {
    u8 unk0[0x1C];
    s32 unk1C;
} Record80105F18;

extern s32 D_801001F4;
extern s32 D_8010227C[];
extern Record80102288 D_80102288[];
extern Record80105F18 *D_80105F18[];
extern s32 *D_8006C160[];
extern s32 *D_8006C1B0[];

/* Copy src into the current player's record (D_801001F4), adding the
   per-variant offsets from D_8006C160 (to field 0xC) and, when `withValue`
   is set, D_8006C1B0 (to the value word) for the player's D_8010227C entry. */
void func_80006078(Record80102288 *src, s32 withValue)
{
    s32 *table;
    float c;
    s32 value;

    D_80102288[D_801001F4].unk10 = src->unk10;
    D_80102288[D_801001F4].unk8 = src->unk8;
    D_80102288[D_801001F4].unk14 = src->unk14;
    D_80102288[D_801001F4].unk18 = src->unk18;
    D_80102288[D_801001F4].unk1C = src->unk1C;
    D_80102288[D_801001F4].unk20 = src->unk20;
    D_80102288[D_801001F4].unk24 = src->unk24;
    D_80102288[D_801001F4].unk28 = src->unk28;
    D_80102288[D_801001F4].unkC = c = src->unkC;
    table = D_8006C160[D_8010227C[D_801001F4]];
    if (table != 0) {
        D_80102288[D_801001F4].unkC = c + (float)table[D_80105F18[D_801001F4]->unk1C];
    }
    if (withValue) {
        D_80102288[D_801001F4].unk4 = src->unk4;
        D_80102288[D_801001F4].value = value = src->value;
        table = D_8006C1B0[D_8010227C[D_801001F4]];
        if (table != 0) {
            D_80102288[D_801001F4].value = value + table[D_80105F18[D_801001F4]->unk1C];
        }
    }
}
