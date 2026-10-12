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

extern s32 D_801001F4;
extern Record80102288 D_80094A08[];

/* Ease the current player's D_80094A08 record 5% of the way towards
   `target`, field by field. */
void func_80004FB8(Record80102288 *target)
{
    D_80094A08[D_801001F4].value += (target->value - D_80094A08[D_801001F4].value) * 0.05f;
    D_80094A08[D_801001F4].unk4 += (target->unk4 - D_80094A08[D_801001F4].unk4) * 0.05f;
    D_80094A08[D_801001F4].unk8 += (target->unk8 - D_80094A08[D_801001F4].unk8) * 0.05f;
    D_80094A08[D_801001F4].unk10 += (target->unk10 - D_80094A08[D_801001F4].unk10) * 0.05f;
    D_80094A08[D_801001F4].unkC += (target->unkC - D_80094A08[D_801001F4].unkC) * 0.05f;
    D_80094A08[D_801001F4].unk14 += (target->unk14 - D_80094A08[D_801001F4].unk14) * 0.05f;
    D_80094A08[D_801001F4].unk18 += (target->unk18 - D_80094A08[D_801001F4].unk18) * 0.05f;
    D_80094A08[D_801001F4].unk1C += (target->unk1C - D_80094A08[D_801001F4].unk1C) * 0.05f;
    D_80094A08[D_801001F4].unk20 += (target->unk20 - D_80094A08[D_801001F4].unk20) * 0.05f;
    D_80094A08[D_801001F4].unk24 += (target->unk24 - D_80094A08[D_801001F4].unk24) * 0.05f;
    D_80094A08[D_801001F4].unk28 += (target->unk28 - D_80094A08[D_801001F4].unk28) * 0.05f;
}
