/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct Racer Racer;
struct Racer {
    u8 pad0[0x18];
    void *next;
    void *update;
    s32 drive;
    float throttle;
    s32 brake;
    u8 pad2C[0x4];
    s32 controlTimer;
    u8 pad34[0x14];
    u8 slot;
    u8 pad49[0x1B];
    s32 place;
    u8 pad68[0x80];
    float forwardSpeed;
    u8 padEC[0x1EC];
    float unk2D8;
    u8 pad2DC[0x8];
    float unk2E4;
    u8 pad2E8[0xC];
}; /* 0x2F4 bytes */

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
extern void D_80002DA4(void);
extern void AiAutoShift(Racer *, s32 *);
extern void AiSteer(Racer *);

/* Per-frame callback for racer records (installed by RacerInitDemoControls).
   At timer 0 it seeds unk2D8/unk2E4 from the course tables and hands over
   to D_80002DA4; after 60 frames it nudges throttle (0..1.5) by 0.05 to
   keep progress within 2% of the record in gTextCellWidth[slot]. */
void AiStartControl(Racer *r)
{
    s32 slot;
    s32 go;

    r->brake = 0;
    r->throttle = 1.5f;
    AiAutoShift(r, &r->drive);
    AiSteer(r);
    slot = r->slot & 0xF;
    if (r->controlTimer == 0) {
        if (gAiPacing != 0) {
            r->unk2D8 = D_8006BFF4[slot][0] + gAiDifficultyPace[gAiDifficulty].bias;
            if (gAiDifficultyPace[gAiDifficulty].count >= slot) {
                if (r->unk2D8 < D_80103EC8) {
                    r->unk2D8 = D_80103EC8 * 0.85f;
                }
                if (r->unk2E4 < D_80103ED4) {
                    r->unk2E4 = D_80103ED4 * 0.85f;
                }
                if (gAiDifficulty >= 3 && r->place == 0) {
                    r->unk2E4 += -0.02f;
                    r->unk2D8 += -0.02f;
                }
            }
        }
        r->next = r->update = D_80002DA4;
        return;
    }
    if ((gRacers & 0x400001) == 0x400001 && gAiPacing != 0) {
        r->unk2D8 = 2.0f * D_8006BFF4[slot][0] + gAiDifficultyPace[gAiDifficulty].bias;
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
