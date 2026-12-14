/* kmc-flags: -g */
#include "offroad_racer.h"

extern Racer gRacers[];
extern s32 gNumRacers;
extern s16 gAiPacing;
extern s32 gGameMode;
extern void RacerPhysicsDrive(Racer *);
extern void AiStartControl(Racer *);

/* Demo mode: give every racer the drive physics and the AI controller; the AI
   starts after 7 seconds when pacing is on in mode 1, else staggered by racer index. */
void RacerInitDemoControls(void)
{
    s32 i;

    for (i = 0; i < gNumRacers; i++) {
        Racer *record = &gRacers[i];

        record->physicsFunc = RacerPhysicsDrive;
        record->defaultControlFunc = AiStartControl;
        record->controlFunc = AiStartControl;
        record->brake = 1.0f;
        if (gAiPacing != 0 && gGameMode == 1) {
            record->controlTimer = 420;
        } else {
            record->controlTimer = record->index * 60;
        }
    }
}
