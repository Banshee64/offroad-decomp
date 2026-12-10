/* kmc-flags: -g */
#include "offroad_scene.h"


typedef struct {
    s32 count;
    float bias;
} CourseTune;

extern s16 gAiDifficulty;
extern s16 gAiPacing;
extern float D_8006BFF4[][4];
extern CourseTune gAiDifficultyPace[];
extern s32 gRacers;
extern float D_80103EC8;
extern float D_80103ED4;
extern Racer *gTextCellWidth[];
extern void D_80002DA4(Racer *);
extern void AiAutoShift(Racer *, RacerControls *);
extern void AiSteer(Racer *);

/* Per-frame callback for racer records (installed by RacerInitDemoControls).
   At timer 0 it seeds torqueScale/speedBonus from the course tables and hands over
   to D_80002DA4; after 60 frames it nudges throttle (0..1.5) by 0.05 to
   keep progress within 2% of the record in gTextCellWidth[slot]. */
void AiStartControl(Racer *r)
{
    s32 slot;
    s32 go;

    r->brake = 0;
    r->throttle = 1.5f;
    AiAutoShift(r, (RacerControls *)&r->steer);
    AiSteer(r);
    slot = RACER_AI_PLACE_BYTE(r) & 0xF;
    if (r->controlTimer == 0) {
        if (gAiPacing != 0) {
            r->torqueScale = D_8006BFF4[slot][0] + gAiDifficultyPace[gAiDifficulty].bias;
            if (gAiDifficultyPace[gAiDifficulty].count >= slot) {
                if (r->torqueScale < D_80103EC8) {
                    r->torqueScale = D_80103EC8 * 0.85f;
                }
                if (r->speedBonus < D_80103ED4) {
                    r->speedBonus = D_80103ED4 * 0.85f;
                }
                if (gAiDifficulty >= 3 && r->place == 0) {
                    r->speedBonus += -0.02f;
                    r->torqueScale += -0.02f;
                }
            }
        }
        r->controlFunc = r->defaultControlFunc = D_80002DA4;
        return;
    }
    if ((gRacers & 0x400001) == 0x400001 && gAiPacing != 0) {
        r->torqueScale = 2.0f * D_8006BFF4[slot][0] + gAiDifficultyPace[gAiDifficulty].bias;
    }
    if (r->controlTimer >= 61) {
        if (gAiPacing != 0) {
            go = gAiDifficultyPace[gAiDifficulty].count < slot;
        } else {
            go = slot >= 2;
        }
        if (go) {
            Racer *ref = gTextCellWidth[slot];

            if (r->forwardSpeed < ref->forwardSpeed * 0.98f) {
                r->throttle += 0.05f;
                if (r->throttle > 1.5f) {
                    r->throttle = 1.5f;
                }
            } else if (ref->forwardSpeed * 1.02f < r->forwardSpeed) {
                r->throttle -= 0.05f;
                if (r->throttle < 0.0f) {
                    r->throttle = 0.0f;
                }
            }
        }
    }
}
