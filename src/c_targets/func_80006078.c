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

extern s32 gCameraView;
extern s32 gCameraMode[];
extern Record80102288 gCameraTarget[];
extern Record80105F18 *gCameraTargets[];
extern s32 *gCameraModeAdjC[];
extern s32 *gCameraModeAdjValue[];

/* Copy src into the current player's record (gCameraView), adding the
   per-variant offsets from gCameraModeAdjC (to field 0xC) and, when `withValue`
   is set, gCameraModeAdjValue (to the value word) for the player's gCameraMode entry. */
void CameraLoadParams(Record80102288 *src, s32 withValue)
{
    s32 *table;
    float c;
    s32 value;

    gCameraTarget[gCameraView].unk10 = src->unk10;
    gCameraTarget[gCameraView].unk8 = src->unk8;
    gCameraTarget[gCameraView].unk14 = src->unk14;
    gCameraTarget[gCameraView].unk18 = src->unk18;
    gCameraTarget[gCameraView].unk1C = src->unk1C;
    gCameraTarget[gCameraView].unk20 = src->unk20;
    gCameraTarget[gCameraView].unk24 = src->unk24;
    gCameraTarget[gCameraView].unk28 = src->unk28;
    gCameraTarget[gCameraView].unkC = c = src->unkC;
    table = gCameraModeAdjC[gCameraMode[gCameraView]];
    if (table != 0) {
        gCameraTarget[gCameraView].unkC = c + (float)table[gCameraTargets[gCameraView]->unk1C];
    }
    if (withValue) {
        gCameraTarget[gCameraView].unk4 = src->unk4;
        gCameraTarget[gCameraView].value = value = src->value;
        table = gCameraModeAdjValue[gCameraMode[gCameraView]];
        if (table != 0) {
            gCameraTarget[gCameraView].value = value + table[gCameraTargets[gCameraView]->unk1C];
        }
    }
}
