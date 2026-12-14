/* kmc-flags: -g */
#include "offroad_track.h"

extern s16 gAiDifficulty;
extern s16 gAiPacing;
extern TrackAiPaceRow gAiPaceTable[];
extern TrackAiPace gAiDifficultyPace[];
extern s32 gRacers;
extern float D_80103EC8;
extern float D_80103ED4;
extern Racer *gRacersByPlace[];
extern void AiControl(Racer *);
extern void AiAutoShift(Racer *, RacerControls *);
extern void AiSteer(Racer *);

/* Per-frame callback for racer records (installed by RacerInitDemoControls).
   At timer 0 it seeds torqueScale/speedBonus from the course tables and hands over
   to AiControl; after 60 frames it nudges throttle (0..1.5) by 0.05 to
   keep its speed within 2% of the racer two places ahead (gRacersByPlace[slot - 2]). */
void AiStartControl(Racer *racer)
{
    s32 slot;
    s32 go;

    racer->brake = 0;
    racer->throttle = 1.5f;
    AiAutoShift(racer, (RacerControls *)&racer->steer);
    AiSteer(racer);
    slot = RACER_AI_PLACE_BYTE(racer) & 0xF;
    if (racer->controlTimer == 0) {
        if (gAiPacing != 0) {
            racer->torqueScale = gAiPaceTable[slot].torqueScale + gAiDifficultyPace[gAiDifficulty].bias;
            if (gAiDifficultyPace[gAiDifficulty].count >= slot) {
                if (racer->torqueScale < D_80103EC8) {
                    racer->torqueScale = D_80103EC8 * 0.85f;
                }
                if (racer->speedBonus < D_80103ED4) {
                    racer->speedBonus = D_80103ED4 * 0.85f;
                }
                if (gAiDifficulty >= 3 && racer->place == 0) {
                    racer->speedBonus += -0.02f;
                    racer->torqueScale += -0.02f;
                }
            }
        }
        racer->controlFunc = racer->defaultControlFunc = AiControl;
        return;
    }
    if ((gRacers & 0x400001) == 0x400001 && gAiPacing != 0) {
        racer->torqueScale = 2.0f * gAiPaceTable[slot].torqueScale + gAiDifficultyPace[gAiDifficulty].bias;
    }
    if (racer->controlTimer >= 61) {
        if (gAiPacing != 0) {
            go = gAiDifficultyPace[gAiDifficulty].count < slot;
        } else {
            go = slot >= 2;
        }
        if (go) {
            Racer *ref = gRacersByPlace[slot - 2];

            if (racer->forwardSpeed < ref->forwardSpeed * 0.98f) {
                racer->throttle += 0.05f;
                if (racer->throttle > 1.5f) {
                    racer->throttle = 1.5f;
                }
            } else if (ref->forwardSpeed * 1.02f < racer->forwardSpeed) {
                racer->throttle -= 0.05f;
                if (racer->throttle < 0.0f) {
                    racer->throttle = 0.0f;
                }
            }
        }
    }
}
