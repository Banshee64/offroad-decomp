/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    float x, y, z;
} Vec3f;

typedef struct Player Player;
struct Player {
    s32 flags;
    u8 pad4[0xC];
    s32 *body;
    void (*unk14)(Player *);
    u8 pad18[0x1C];
    s32 section;
    u8 pad38[0x18];
    s32 pathDist;
    s32 progress;
    u8 pad58[0x4];
    float roadPos;
    u8 pad60[0x10];
    Vec3f unk70;
    u8 pad7C[0xF8];
    s32 unk174;
    u8 pad178[0x64];
    s32 unk1DC;
    u8 pad1E0[0xD8];
    float catchUpBoost;
    u8 pad2BC[0x10];
    float unk2CC;
    float unk2D0;
    u8 pad2D4[0x4];
    float unk2D8;
    float unk2DC;
    u8 pad2E0[0x4];
    float unk2E4;
    Vec3f unk2E8;
}; /* 0x2F4 bytes */

typedef struct {
    s32 flags;
    u8 unk4[12];
} Entry103AFC; /* 16 bytes */

extern u32 *gCurrentTask; /* current scheduler context */
extern Player gRacers[];
extern Player *gRacersByPlace[];
extern Player *gLeadHuman;
extern Entry103AFC *gTrackSections;
extern s32 D_800CF608, gIdleRpmWobbleIndex, gFrameTicks, gPhysicsSubsteps;
extern float gIdleRpmWobble[16];
extern float gIdleRpm, gPhysicsStep;
extern s32 gCatchUpActive, gRaceStarted, gCatchUpTimer, gNumRacers;
extern float gCatchUpWork, gDifficulty, gArcadeValue30Frac;
extern s32 gPrevCheckpointA, gPrevCheckpointB;
extern s16 gAiPacing;
extern void PathSelectCurrent(Player *), PathUpdateProgress(Player *);
extern float PathRoadFraction(Player *);
extern void RacerCheckCheckpoint(Player *, s32);
extern void func_80003CC8(Player *), RacerVelTowardPath(Player *);
extern void TaskSetNext(u32 callback, s32 delay);

/* Per-frame player physics task. Advances the idle-rpm wobble (gIdleRpmWobble),
   handles the catch-up mode (gCatchUpActive: picks the first active player in
   gRacersByPlace as leader and computes each trailing player's boost into
   catchUpBoost), then for every player saves the previous position, runs the
   physics step with the boost temporarily applied to the tuning fields,
   and fires lap/checkpoint callbacks when unk174/unk1DC change. */
void RacerPhysicsTask(void)
{
    s32 i;
    Player *p;

    D_800CF608 = 0;
    gIdleRpm = gIdleRpmWobble[gIdleRpmWobbleIndex] + 750.0f;
    gIdleRpmWobbleIndex = (gIdleRpmWobbleIndex + 1) & 0xF;
    gPhysicsSubsteps = gFrameTicks;
    gPhysicsStep = 1.0f;
    if (gFrameTicks >= 5) {
        gPhysicsSubsteps = 4;
    }
    gCatchUpActive = gRaceStarted;
    if (gCatchUpActive != 0) {
        if ((gCatchUpTimer -= gFrameTicks) <= 0) {
            while ((gCatchUpTimer += 2) <= 0) {
            }
        } else {
            gCatchUpActive = 0;
        }
        gLeadHuman = 0;
        for (i = 0; gLeadHuman == 0 && i < gNumRacers; i++) {
            if (gRacersByPlace[i]->flags & 1) {
                gLeadHuman = gRacersByPlace[i];
            }
        }
    }
    for (i = 0; i < gNumRacers; i++) {
        p = &gRacers[i];
        p->unk2E8 = p->unk70;
    }
    for (i = 0; i < gNumRacers; i++) {
        p = &gRacers[i];
        if (gCatchUpActive != 0 && !(p->flags & 8) && gLeadHuman != 0) {
            if ((gCatchUpWork = gLeadHuman->progress - p->progress) < 0.0f) {
                gCatchUpWork = 0.0f;
            }
            if ((gCatchUpWork *= 2.6041667e-5f) > 1.0f) {
                gCatchUpWork = 1.0f;
            }
            if (gAiPacing == 0 && !(p->flags & 1)) {
                gCatchUpWork *= gDifficulty * 0.65f + 0.35f;
            }
            if ((gCatchUpWork -= p->catchUpBoost) < 0.0f) gCatchUpWork *= 0.01f; else gCatchUpWork *= 0.3f;
            p->catchUpBoost += gCatchUpWork;
        } else {
            p->catchUpBoost = 0.0f;
        }
        gPrevCheckpointA = p->unk174;
        gPrevCheckpointB = p->unk1DC;
        PathSelectCurrent(p);
        gCatchUpWork = p->catchUpBoost;
        p->unk2D8 += gCatchUpWork * 0.1f;
        p->unk2D0 += gCatchUpWork * 0.3f;
        p->unk2CC += gCatchUpWork * 0.25f;
        p->unk2DC -= gCatchUpWork * 0.2f;
        if (gAiPacing == 0) {
            p->unk2E4 += gCatchUpWork * ((1.0f - gArcadeValue30Frac) * 7.822222f + 62.577778f);
        }
        if (p->unk14 != 0) {
            p->unk14(p);
        }
        p->unk2D8 -= gCatchUpWork * 0.1f;
        p->unk2D0 -= gCatchUpWork * 0.3f;
        p->unk2CC -= gCatchUpWork * 0.25f;
        p->unk2DC += gCatchUpWork * 0.2f;
        if (gAiPacing == 0) {
            p->unk2E4 -= gCatchUpWork * ((1.0f - gArcadeValue30Frac) * 7.822222f + 62.577778f);
        }
        PathUpdateProgress(p);
        p->roadPos = PathRoadFraction(p);
        p->body[8] = p->pathDist;
        if (!(p->flags & 8)) {
            if (gPrevCheckpointA != p->unk174) {
                RacerCheckCheckpoint(p, p->unk174);
                if (gPrevCheckpointA > p->unk174 && (p->flags & 0x100)) {
                    func_80003CC8(p);
                }
            } else if (gPrevCheckpointB != p->unk1DC) {
                RacerCheckCheckpoint(p, p->unk1DC);
                if (gPrevCheckpointB > p->unk1DC && (p->flags & 0x100)) {
                    func_80003CC8(p);
                }
            }
            if (gTrackSections[p->section].flags & 8) {
                RacerVelTowardPath(p);
            }
        }
    }
    TaskSetNext(gCurrentTask[1], 1);
}
