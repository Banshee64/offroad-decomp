/* kmc-flags: -g */
#include "offroad_race.h"

extern u32 *gCurrentTask; /* current scheduler context */
extern Racer gRacers[];
extern Racer *gRacersByPlace[];
extern Racer *gLeadHuman;
extern TrackSection *gTrackSections;
extern s32 D_800CF608; /* write-only: cleared here, never read */
extern s32 gIdleRpmWobbleIndex, gFrameTicks, gPhysicsSubsteps;
extern float gIdleRpmWobble[16];
extern float gIdleRpm, gPhysicsStep;
extern s32 gCatchUpActive, gRaceStarted, gCatchUpTimer, gNumRacers;
extern float gCatchUpWork, gDifficulty, gArcadeValue30Frac;
extern s32 gPrevCheckpointA, gPrevCheckpointB;
extern s16 gAiPacing;
extern void PathSelectCurrent(Racer *), PathUpdateProgress(Racer *);
extern float PathRoadFraction(Racer *);
extern void RacerCheckCheckpoint(Racer *, s32);
extern void RacerStartWrongWayTurn(Racer *), RacerVelTowardPath(Racer *);
extern void TaskSetNext(u32 callback, s32 delay);

/* Per-frame player physics task. Advances the idle-rpm wobble (gIdleRpmWobble),
   handles the catch-up mode (gCatchUpActive: picks the first active player in
   gRacersByPlace as leader and computes each trailing player's boost into
   catchUpBoost), then for every player saves the previous position, runs the
   physics step with the boost temporarily applied to the tuning fields,
   and fires lap/checkpoint callbacks when wheel[0]/[1].cell change. */
void RacerPhysicsTask(void)
{
    s32 i;
    Racer *p;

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
        p->prevPos = p->pos;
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
        gPrevCheckpointA = p->wheel[0].cell;
        gPrevCheckpointB = p->wheel[1].cell;
        PathSelectCurrent(p);
        gCatchUpWork = p->catchUpBoost;
        p->torqueScale += gCatchUpWork * 0.1f;
        p->boost += gCatchUpWork * 0.3f;
        p->droopRate += gCatchUpWork * 0.25f;
        p->gripScale -= gCatchUpWork * 0.2f;
        if (gAiPacing == 0) {
            p->speedBonus += gCatchUpWork * ((1.0f - gArcadeValue30Frac) * 7.822222f + 62.577778f);
        }
        if (p->physicsFunc != 0) {
            p->physicsFunc(p);
        }
        p->torqueScale -= gCatchUpWork * 0.1f;
        p->boost -= gCatchUpWork * 0.3f;
        p->droopRate -= gCatchUpWork * 0.25f;
        p->gripScale += gCatchUpWork * 0.2f;
        if (gAiPacing == 0) {
            p->speedBonus -= gCatchUpWork * ((1.0f - gArcadeValue30Frac) * 7.822222f + 62.577778f);
        }
        PathUpdateProgress(p);
        p->roadPos = PathRoadFraction(p);
        p->body->progress = p->pathDist;
        if (!(p->flags & 8)) {
            if (gPrevCheckpointA != p->wheel[0].cell) {
                RacerCheckCheckpoint(p, p->wheel[0].cell);
                if (gPrevCheckpointA > p->wheel[0].cell && (p->flags & 0x100)) {
                    RacerStartWrongWayTurn(p);
                }
            } else if (gPrevCheckpointB != p->wheel[1].cell) {
                RacerCheckCheckpoint(p, p->wheel[1].cell);
                if (gPrevCheckpointB > p->wheel[1].cell && (p->flags & 0x100)) {
                    RacerStartWrongWayTurn(p);
                }
            }
            if (gTrackSections[p->section].flags & 8) {
                RacerVelTowardPath(p);
            }
        }
    }
    TaskSetNext(gCurrentTask[1], 1);
}
