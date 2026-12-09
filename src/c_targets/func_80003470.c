/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct Record80103BF0 Record80103BF0;
struct Record80103BF0 {
    u32 flags;
    u8 unk4[0x18 - 0x4];
    void (*callback)(Record80103BF0 *);
    u8 unk1C[0x24 - 0x1C];
    s32 throttle;
    u8 unk28[0x30 - 0x28];
    s32 controlTimer;
    u8 unk34[0x2BC - 0x34];
    s32 nitroTimer;
    s32 timer2C0;
    u8 unk2C4[0x2D0 - 0x2C4];
    float unk2D0;
    float unk2D4;
    float unk2D8;
    float unk2DC;
    float unk2E0;
    u8 unk2E4[0x2F4 - 0x2E4];
}; /* 0x2F4 bytes */

extern u32 *gCurrentTask; /* current scheduler context */
extern s32 gFrameTicks;
extern s32 gPhysicsSubsteps;
extern float gPhysicsStep;
extern s32 gNumRacers;
extern s32 gRaceStarted;
extern Record80103BF0 gRacers[];
extern void AiUpdateCatchUp(void);
extern void PathSelectCurrent(Record80103BF0 *);
extern void TaskSetNext(u32 callback, s32 delay);

/* Per-frame racer task: after AiUpdateCatchUp, set the frame step
   gPhysicsSubsteps (ticks, capped at 4) and gPhysicsStep = 1, then for every
   record run down its timers (word 0x30 only once gRaceStarted is set,
   clearing flags 0xC00000 when it expires; word 0x2BC adjusts four
   floats on expiry; word 0x2C0), clear flag 0x2000, call PathSelectCurrent
   and the record's callback (unless flag 0x40000000), and zero word 0x24
   for flag 0x200 records. */
void RacerControlTask(void)
{
    s32 i;
    Record80103BF0 *rec;

    AiUpdateCatchUp();
    gPhysicsSubsteps = gFrameTicks;
    gPhysicsStep = 1.0f;
    if (gFrameTicks > 4) {
        gPhysicsSubsteps = 4;
    }
    for (i = 0; i < gNumRacers; i++) {
        rec = &gRacers[i];
        if (gRaceStarted != 0 && rec->controlTimer != 0) {
            rec->controlTimer -= gFrameTicks;
            if (rec->controlTimer < 0) {
                rec->controlTimer = 0;
            }
        }
        if ((rec->flags & 0xC00000) && rec->controlTimer == 0) {
            rec->flags &= ~0xC00000;
        }
        rec->flags &= ~0x2000;
        if (rec->nitroTimer != 0) {
            rec->nitroTimer -= gFrameTicks;
            if (rec->nitroTimer <= 0) {
                rec->nitroTimer = 0;
                rec->unk2D8 -= 0.67f;
                rec->unk2D0 -= 0.3f;
                rec->unk2DC += 0.15f;
                rec->unk2D4 = rec->unk2E0;
            }
        }
        if (rec->timer2C0 != 0) {
            rec->timer2C0 -= gFrameTicks;
            if (rec->timer2C0 < 0) {
                rec->timer2C0 = 0;
            }
        }
        PathSelectCurrent(rec);
        if (!(rec->flags & 0x40000000) && rec->callback != 0) {
            rec->callback(rec);
        }
        if (rec->flags & 0x200) {
            rec->throttle = 0;
        }
    }
    TaskSetNext(gCurrentTask[1], 1);
}
