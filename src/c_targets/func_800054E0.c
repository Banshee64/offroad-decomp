/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    s32 value;
    s32 unk4;
    s32 unk8;
    float unkC;
    float unk10;
    float unk14[6];
} Record80102288; /* 44 bytes */

typedef struct {
    s32 unk0;
    s32 angle;
    u8 unk8[0x3C - 0x8];
    float x;
    float unk40;
    float z;
} Camera;

typedef struct {
    u8 unk0[0x30];
    float x;
    float unk34;
    float z;
    u8 unk3C[0x40 - 0x3C];
    s32 unk40;
} Object;

typedef struct {
    u8 unk0[0x54];
    s32 progress;
    u8 unk58[0x2F4 - 0x58];
} Record80103BF0; /* 0x2F4 bytes */

/* Part of a 0x2F4-byte per-player record (view starts at 0x80096AD4). */
typedef struct {
    u8 unk0[0x20];
    s32 progress;
    u8 unk24[0x2F4 - 0x24];
} Record80096AD4;

extern s32 gCameraView;
extern s32 gCameraMode[];
extern Object *gCameraTargets[];
extern Camera *gCamera;
extern s32 gPlayerRacers[];
extern Record80103BF0 gRacers[];
extern Record80096AD4 D_80096AD4[];
extern s32 gCameraEasing[];
extern Record80102288 gCameraKeyParams[];
extern Record80102288 gCameraTarget[];
extern float D_8006C2A4[];
extern Record80102288 *gCameraPresets[];
extern s32 AngleAtan2Lerp(float, float);
extern void CameraEaseKeyParams(Record80102288 *);
extern void CameraAdjustToRoad(Record80102288 *);
extern void CameraFollow(Record80102288 *);
extern void CameraUpdateFollower(void);

/* Camera modes 10 and 11 for the current player: mode 10 aims at the
   player's object and switches to mode 11 once the leader is more than
   1280 ahead, seeding the gCameraKeyParams target; mode 11 eases towards the
   mode's preset. Then CameraUpdateFollower. */
void CameraModeWaitChase(void)
{
    s32 d;

    switch (gCameraMode[gCameraView]) {
    case 10:
        gCamera->angle = AngleAtan2Lerp(gCameraTargets[gCameraView]->x - gCamera->x,
                                          gCameraTargets[gCameraView]->z - gCamera->z);
        d = gRacers[gPlayerRacers[0]].progress - D_80096AD4[gCameraView].progress;
        if (d <= 1280) {
            break;
        }
        gCameraEasing[gCameraView] = 1;
        gCameraMode[gCameraView] = 11;
        gCameraKeyParams[gCameraView].value = gCamera->unk0;
        gCameraKeyParams[gCameraView].unk4 = gCameraTargets[gCameraView]->unk40 - gCamera->angle;
        gCameraKeyParams[gCameraView].unk8 = 0;
        gCameraKeyParams[gCameraView].unk10 = 0.0f;
        gCameraKeyParams[gCameraView].unkC = d;
        gCameraKeyParams[gCameraView].unk14[0] = D_8006C2A4[0];
        gCameraKeyParams[gCameraView].unk14[1] = D_8006C2A4[1];
        gCameraKeyParams[gCameraView].unk14[2] = D_8006C2A4[2];
        gCameraKeyParams[gCameraView].unk14[3] = D_8006C2A4[3];
        gCameraKeyParams[gCameraView].unk14[4] = D_8006C2A4[4];
        gCameraKeyParams[gCameraView].unk14[5] = D_8006C2A4[5];
    case 11:
        CameraEaseKeyParams(gCameraPresets[gCameraMode[gCameraView]]);
        CameraAdjustToRoad(&gCameraKeyParams[gCameraView]);
        CameraFollow(&gCameraTarget[gCameraView]);
        break;
    }
    CameraUpdateFollower();
}
