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
    float brake;
    u8 unk2C[4];
    s32 controlTimer;
    u8 unk34[0x2F4 - 0x34];
} Record80103BF0; /* 0x2F4 bytes */

extern Record80103BF0 gRacers[];
extern s32 gNumRacers;
extern s16 D_8006BFC6;
extern s32 gGameMode;
extern void RacerPhysicsDrive(void);
extern void AiStartControl(void);

void RacerInitDemoControls(void)
{
    s32 i;

    for (i = 0; i < gNumRacers; i++) {
        Record80103BF0 *record = &gRacers[i];

        record->unk14 = (u32)RacerPhysicsDrive;
        record->unk1C = (u32)AiStartControl;
        record->unk18 = (u32)AiStartControl;
        record->brake = 1.0f;
        if (D_8006BFC6 != 0 && gGameMode == 1) {
            record->controlTimer = 420;
        } else {
            record->controlTimer = record->unk8 * 60;
        }
    }
}
