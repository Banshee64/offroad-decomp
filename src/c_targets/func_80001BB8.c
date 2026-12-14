/* kmc-flags: -g */
#include "offroad_racer.h"

extern Racer gRacers[];
extern s32 gNumRacers;
extern s32 gCatchUpTimer;
extern float gDifficulty;
extern void AiInitCatchUp(void);
extern void RacerPhysicsPreRace(Racer *);
extern void AiStartControl(Racer *);
extern void RacerControlFromLink(Racer *);

/* Race start: pre-race physics for every racer; local racers get the AI start
   controller with a difficulty-scaled delay, link racers the link controller. */
void RacerInitRaceControls(void)
{
    s32 i;

    AiInitCatchUp();
    gCatchUpTimer = 300;
    for (i = 0; i < gNumRacers; i++) {
        Racer *record = &gRacers[i];

        record->physicsFunc = RacerPhysicsPreRace;
        if (!(record->flags & 1)) {
            record->defaultControlFunc = AiStartControl;
            record->controlFunc = 0;
            record->controlTimer = (gDifficulty + 1.0f) * 0.5f * (float)(record->index * 60 + 180);
        } else {
            record->defaultControlFunc = RacerControlFromLink;
            record->controlFunc = RacerControlFromLink;
            record->controlTimer = 300;
        }
        record->brake = 1.0f;
    }
}
