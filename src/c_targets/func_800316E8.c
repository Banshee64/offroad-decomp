/* kmc-flags: -g */
#include "offroad_race.h"

extern s32 gRacerInitMask;
extern u32 gAiTuningBase[6];
extern s32 gGameMode;
extern s32 gNumRacers;
extern s32 gNumHumanRacers;
extern float gReciprocals[];
extern u32 gGridEntryFlags[];
extern RaceTuning gPlayerTuning[];
extern s32 gRacerObjs[];
extern Racer gRacers[];
extern s32 gLinkSession;
extern void RacerInit(Racer *, s32, s32);
extern void RacerApplyTuning(Racer *, RaceTuning *);
extern void RacerTuneByDifficulty(Racer *, u32 *, float);
extern float RacerDriveRatioAddTopSpeed(Racer *, float);
extern void MarkerCreate(s32, Racer *);
extern void ObjAdd(s32);

/* Race-start setup for every racer record. In mode 3 (gGameMode) it first
   collects the best per-slot times from gPlayerTuning and counts flagged
   entries; racers then get flags and a start gap from gGridEntryFlags, and
   RacerApplyTuning or RacerTuneByDifficulty places them. limit is reused as the
   table index in the first loop (retail shares the register). */
void RacerInitAll(void)
{
    s32 i;
    s32 n;
    s32 count;
    s32 limit;
    s32 obj;
    Racer *r;
    float gap;
    float scale;

    gRacerInitMask = 0;
    for (i = 0; i < sizeof(gAiTuningBase) / sizeof(gAiTuningBase[0]); i++) {
        gAiTuningBase[i] = 0;
    }
    n = 0;
    if (gGameMode == 3) {
        gap = gReciprocals[gNumRacers - gNumHumanRacers];
        count = 0;
        for (i = 0; i < gNumRacers; i++) {
            if (gGridEntryFlags[i] & 0x80000000) {
                u32 t;

                limit = gGridEntryFlags[i] & 0xFFFF;
                t = gPlayerTuning[limit].value[i];

                if (gAiTuningBase[i] < t) {
                    gAiTuningBase[i] = t;
                }
                if (gGridEntryFlags[i] & 0x40000000) {
                    count++;
                }
            }
        }
        scale = count * gReciprocals[gNumHumanRacers];
    } else {
        gap = 0.0f;
        scale = gap;
    }
    limit = scale * (gNumRacers - gNumHumanRacers);
    for (i = 0; i < gNumRacers; i++) {
        obj = gRacerObjs[i];
        r = &gRacers[i];
        RacerInit(r, obj, i);
        if (gGameMode == 3) {
            if (gGridEntryFlags[i] & 0x08000000) {
                r->flags |= 4;
            }
            if (gGridEntryFlags[i] & 0x10000000) {
                r->flags |= 0xC0000000;
            }
            if ((s32)gGridEntryFlags[i] < 0) {
                r->flags |= 1;
            } else if (++n >= limit) {
                r->flags |= 0x20000000;
            }
            if (gGridEntryFlags[i] & 0x40000000) {
                r->flags |= 0x20000000;
            }
            if (gGridEntryFlags[i] & 0x20000000) {
                r->flags |= 2;
            }
            r->slot = (u16)gGridEntryFlags[i];
            if (r->flags & 1) {
                RacerApplyTuning(r, &gPlayerTuning[r->slot]);
            } else {
                RacerTuneByDifficulty(r, gAiTuningBase, n * gap);
            }
            if (r->flags & 0x20000000) {
                r->torqueScale += 0.1f;
                r->baseDriveRatio = r->driveRatio = RacerDriveRatioAddTopSpeed(r, 3.9111111f);
            }
            if (r->flags & 0x100000) {
                r->boost += 0.17999999f; /* 0x3E3851EB */
                r->droopRate += 0.255f;
                r->gripScale -= 0.24f;
            }
            if (gLinkSession != 0 && (r->flags & 3) == 1) {
                MarkerCreate(r->slot, r);
            }
        }
        ObjAdd(obj);
    }
}
