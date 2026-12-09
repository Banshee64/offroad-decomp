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
    float brake;
    u8 unk2C[4];
    s32 controlTimer;
    u8 unk34[0x2F4 - 0x34];
} Record80103BF0; /* 0x2F4 bytes */

extern Record80103BF0 gRacers[];
extern s32 gNumRacers;
extern s32 gCatchUpTimer;
extern float gDifficulty;
extern void AiInitCatchUp(void);
extern void RacerPhysicsPreRace(void);
extern void AiStartControl(void);
extern void RacerControlFromLink(void);

void RacerInitRaceControls(void)
{
    s32 i;

    AiInitCatchUp();
    gCatchUpTimer = 300;
    for (i = 0; i < gNumRacers; i++) {
        Record80103BF0 *record = &gRacers[i];

        record->unk14 = (u32)RacerPhysicsPreRace;
        if (!(record->flags & 1)) {
            record->unk1C = (u32)AiStartControl;
            record->unk18 = 0;
            record->controlTimer = (gDifficulty + 1.0f) * 0.5f * (float)(record->unk8 * 60 + 180);
        } else {
            record->unk1C = (u32)RacerControlFromLink;
            record->unk18 = (u32)RacerControlFromLink;
            record->controlTimer = 300;
        }
        record->brake = 1.0f;
    }
}
