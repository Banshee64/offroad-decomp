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

extern s32 gCameraView;
extern Record80102288 gCameraKeyParams[];

/* Ease the current player's gCameraKeyParams record 5% of the way towards
   `target`, field by field. */
void CameraEaseKeyParams(Record80102288 *target)
{
    gCameraKeyParams[gCameraView].value += (target->value - gCameraKeyParams[gCameraView].value) * 0.05f;
    gCameraKeyParams[gCameraView].unk4 += (target->unk4 - gCameraKeyParams[gCameraView].unk4) * 0.05f;
    gCameraKeyParams[gCameraView].unk8 += (target->unk8 - gCameraKeyParams[gCameraView].unk8) * 0.05f;
    gCameraKeyParams[gCameraView].unk10 += (target->unk10 - gCameraKeyParams[gCameraView].unk10) * 0.05f;
    gCameraKeyParams[gCameraView].unkC += (target->unkC - gCameraKeyParams[gCameraView].unkC) * 0.05f;
    gCameraKeyParams[gCameraView].unk14 += (target->unk14 - gCameraKeyParams[gCameraView].unk14) * 0.05f;
    gCameraKeyParams[gCameraView].unk18 += (target->unk18 - gCameraKeyParams[gCameraView].unk18) * 0.05f;
    gCameraKeyParams[gCameraView].unk1C += (target->unk1C - gCameraKeyParams[gCameraView].unk1C) * 0.05f;
    gCameraKeyParams[gCameraView].unk20 += (target->unk20 - gCameraKeyParams[gCameraView].unk20) * 0.05f;
    gCameraKeyParams[gCameraView].unk24 += (target->unk24 - gCameraKeyParams[gCameraView].unk24) * 0.05f;
    gCameraKeyParams[gCameraView].unk28 += (target->unk28 - gCameraKeyParams[gCameraView].unk28) * 0.05f;
}
