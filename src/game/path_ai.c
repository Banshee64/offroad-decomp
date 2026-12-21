/* Racer path progress, AI driving and the animation pool
 * (0x80000450-0x80004420).
 * One retail object: a pad word follows it. */
/* module: 0x80000450 0x80004420 */
/* kmc-flags: -g */
#include "offroad_racer.h"
#include "offroad_track.h"
#include "offroad_draw.h"
#include "offroad_race.h"
#include "offroad_collision.h"
#include "offroad_scene.h"
#include "offroad_types.h"
#include "offroad_object.h"
#include "offroad_names.h"

extern TrackPath *gCurPath;
extern RacerVec3 *gPathEdgeA;
extern RacerVec3 *gPathEdgeB;
extern float sqrtf(float);
extern float FloatRecipSafe(float);
extern s32 gPathBranchCounter; /* branch selection counter */
extern void PathSelectCurrent(Racer *);
extern s32 gPathPrevPoint;
extern s32 gPathCurPoint;
extern float gPathSegProgress;
extern RacerVec3 gPathScratchDir;
extern RacerVec3 gPathScratchOfs;
extern void RacerCheckOvertake(Racer *);
extern void PathStepPoint(Racer *);
extern void RacerFinish(Racer *);
extern void PathUpdateProgress(Racer *);
extern s16 gAiDifficulty;
extern s16 gAiPacing;
extern TrackAiPace gAiDifficultyPace[];
extern s32 gNextCheckpoint;
extern s32 gCheckpointBonusIdx;
extern s32 AngleAtan2(float, float);
extern void PathSnapNearest(Racer *);
extern float PathRoadFraction(Racer *);
extern float gRacer0TorqueScale;
extern float gRacer0SpeedBonus;
extern void RacerPhysicsDrive(Racer *);
extern void AiStartControl(Racer *);
extern s32 gCatchUpTimer;
extern float gDifficulty;
extern void AiInitCatchUp(void);
extern void RacerPhysicsPreRace(Racer *);
extern void RacerControlFromLink(Racer *);
extern float gAiShiftUpRpm[]; /* shift-up thresholds by gear */
extern float gAiShiftDownRpm[]; /* shift-down thresholds by gear */
extern s32 gAiSteerLookahead[];
extern s32 gAiLookLastPoint;
extern s32 gAiLookCount;
extern s32 gAiLookStart;
extern float gAiLookTurnSum;
extern float gAiLookHeading;
extern float gAiLookHeadingBase;
extern float gAiSteerAngleErr;
extern float gAiLaneWeightA;
extern float gAiLaneWeightB;
extern RacerVec3 *gAiEdgeA;
extern RacerVec3 *gAiEdgeB;
extern RacerVec3 gAiSteerTarget;
extern s32 gAiLaneOccupied[];
extern s32 gPlayer2Racer;
extern float gAiThrottleScale;
extern s32 AiPaceMode(Racer *);
extern float gCatchUpBase, gCatchUpGain;
extern s32 gCatchUpDisabled;
extern void RacerSyncBody(Racer *, RacerBody *);
extern s32 gPhysicsSubsteps;
extern float gPhysicsStep;
extern void AiUpdateCatchUp(void);
extern Racer *gLeadHuman;
extern s32 gPhysicsTaskUnused; /* write-only: cleared here, never read */
extern s32 gIdleRpmWobbleIndex;
extern float gIdleRpmWobble[16];
extern float gIdleRpm;
extern s32 gCatchUpActive;
extern float gCatchUpWork, gArcadeDifficultyFrac;
extern s32 gPrevCheckpointA, gPrevCheckpointB;
extern void RacerStartWrongWayTurn(Racer *), RacerVelTowardPath(Racer *);
extern float RacerTrackHeadingDiff(Racer *);
extern void CameraMode1Task(void);
extern TrackAiPace gAiTrackPace[];
extern TrackAiPace gAiStagePace[];
extern s32 gQualifyMode;
extern s32 gQualifyStage;
extern AnimState gAnimPool[], gAnimPoolLast[]; /* gAnimPoolLast: the last entry, gAnimPool[199] (through the parent GCC reuses the address register and drops retail's second lui) */
extern AnimState *gAnimFreeList, *gAnimActiveList;

/* Dot product of two vectors in the XZ plane (Y ignored). */
float VecDotXZ(RacerVec3 *a, RacerVec3 *b) {
    return a->x * b->x + a->z * b->z;
}

/* Make the racer's path current and select its left/right edges (swapped unless gPathDirection is 1). */
void PathSelectCurrent(Racer *racer)
{
    TrackPath *path = racer->path;

    gCurPath = path;
    if (gPathDirection == 1) {
        gPathEdgeA = path->left;
        gPathEdgeB = path->right;
    } else {
        gPathEdgeA = path->right;
        gPathEdgeB = path->left;
    }
}

/* Compare the racer's x/z offset from path point `from` (gPathEdgeA)
   with the matching gPathEdgeB node's offset, both as cross products
   against the from->to segment, giving a ratio clamped to [0, 1].
   Flag 0x4000 marks a negative ratio, 0x8000 one above 1. */
float PathRoadFraction(Racer *racer)
{
    RacerVec3 seg;
    RacerVec3 rel;
    float len;
    float fraction;
    float ref;
    s32 from = racer->prevPathPoint;
    s32 to = racer->pathPoint;

    seg.x = gPathEdgeA[to].x - gPathEdgeA[from].x;
    seg.z = gPathEdgeA[to].z - gPathEdgeA[from].z;
    rel.x = racer->pos.x - gPathEdgeA[from].x;
    rel.z = racer->pos.z - gPathEdgeA[from].z;
    fraction = rel.z * seg.x - rel.x * seg.z;
    len = sqrtf(seg.x * seg.x + seg.z * seg.z);
    rel.x = gPathEdgeB[from].x - gPathEdgeA[from].x;
    rel.z = gPathEdgeB[from].z - gPathEdgeA[from].z;
    ref = rel.z * seg.x - rel.x * seg.z;
    fraction = fraction * len * FloatRecipSafe(len * ref);
    racer->flags &= ~0xC000;
    if (fraction < 0.0f) {
        racer->flags |= 0x4000;
        fraction = 0.0f;
    } else if (fraction > 1.0f) {
        racer->flags |= 0x8000;
        fraction = 1.0f;
    }
    return fraction;
}

/* Locate the racer between its path's two outer edges on segment
   from->to: returns its offset from outerLeft as a fraction of the gap to
   outerRight, stores the gap width in *width and the heading of the segment
   (average of both edges, via AngleAtan2Lerp) in *angle. */
float PathRoadFractionEx(Racer *racer, float *width, s32 *angle)
{
    RacerVec3 seg;
    RacerVec3 rel;
    float len;
    float fraction;
    float ref;
    float scale;
    TrackXZ *left = racer->path->outerLeft;
    s32 to = racer->pathPoint;
    s32 from = racer->prevPathPoint;
    TrackXZ *right = racer->path->outerRight;

    seg.x = left[to].x - left[from].x;
    seg.z = left[to].z - left[from].z;
    rel.x = racer->pos.x - left[from].x;
    rel.z = racer->pos.z - left[from].z;
    fraction = rel.z * seg.x - rel.x * seg.z;
    len = sqrtf(seg.x * seg.x + seg.z * seg.z);
    rel.x = right[from].x - left[from].x;
    rel.z = right[from].z - left[from].z;
    ref = rel.z * seg.x - rel.x * seg.z;
    scale = FloatRecipSafe(len * ref);
    fraction = fraction * len * scale;
    rel.x = right[to].x - right[from].x;
    rel.z = right[to].z - right[from].z;
    *angle = AngleAtan2Lerp((rel.x + seg.x) * 0.5f, (rel.z + seg.z) * 0.5f);
    scale = FloatRecipSafe(len);
    if (ref < 0.0f) {
        *width = -ref * scale;
    } else {
        *width = ref * scale;
    }
    return fraction;
}

/* Move a racer one place up when it has passed the racer ahead of it. */
void RacerCheckOvertake(Racer *racer)
{
    u32 index=racer->place;
    Racer *previous;
    if(!index)return;
    previous=gRacersByPlace[index-1];
    if(!previous)return;
    if(racer->progress<=previous->progress)return;
    if(racer->flags&previous->flags&8)return;
    racer->place=index-1;
    previous->place=index;
    gRacersByPlace[racer->place]=racer;
    gRacersByPlace[previous->place]=previous;
}

/* Step the racer one point along its path (backwards when flag 0x800 is set), choosing
   the branch ten points before the path ends and switching path at its end. */
void PathStepPoint(Racer *racer)
{
    if (racer->flags & 0x800) {
        if (--racer->pathPoint == 10) {
            racer->pathBranch = gPathBranchCounter++ % racer->path->prevCount;
        }
        if (racer->pathPoint <= 0) {
            racer->path = racer->path->prev[racer->pathBranch];
            racer->pathPoint = racer->path->count - 2;
            PathSelectCurrent(racer);
        }
    } else {
        TrackPath *node = racer->path;

        if (++racer->pathPoint == node->count - 10) {
            racer->pathBranch = gPathBranchCounter++ % node->nextCount;
        }
        node = racer->path;
        if (node->count - 2 < racer->pathPoint) {
            TrackPath *next = node->next[racer->pathBranch];

            racer->pathPoint = 1;
            racer->path = next;
            PathSelectCurrent(racer);
        }
    }
    racer->prevPathPoint = racer->pathPoint - 1;
}

/* Track the racer against path points gPathCurPoint (current) and gPathPrevPoint
   (previous), using the edge arrays gPathEdgeB/gPathEdgeA. Updates the
   facing and direction flags (0x100, 0x800), advances to the next point when
   the racer passes the current one (firing the lap checks), and sets
   progress = base + distance along the segment, capped at the segment length.
   gPathScratchDir/gPathScratchOfs are scratch vectors; only x and z are used. */
void PathUpdateProgress(Racer *racer)
{
    float len;
    s32 i;
    s32 j;
    s32 cur;
    s32 prev;

    i = racer->pathPoint;
    j = racer->prevPathPoint;
    gPathScratchDir.x = gPathEdgeB[i].z - gPathEdgeA[i].z;
    gPathScratchDir.z = gPathEdgeA[i].x - gPathEdgeB[i].x;
    gPathCurPoint = i;
    gPathPrevPoint = j;
    if (!(racer->flags & 0x30)) {
        gPathScratchOfs.x = AngleSinCosLerp(MathAngleFromFloat(&racer->angle[1]), &gPathScratchOfs.z);
        if (VecDotXZ(&gPathScratchDir, &gPathScratchOfs) > 0.0f) {
            racer->flags |= 0x100;
        } else {
            racer->flags &= ~0x100;
        }
    }
    if (VecDotXZ(&gPathScratchDir, &racer->vel) > 0.0f) {
        gPathScratchDir.x = gPathEdgeA[gPathPrevPoint].z - gPathEdgeB[gPathPrevPoint].z;
        gPathScratchDir.z = gPathEdgeB[gPathPrevPoint].x - gPathEdgeA[gPathPrevPoint].x;
        gPathScratchOfs.x = racer->pos.x - gPathEdgeB[gPathPrevPoint].x;
        gPathScratchOfs.z = racer->pos.z - gPathEdgeB[gPathPrevPoint].z;
        racer->flags |= 0x800;
    } else {
        gPathScratchOfs.x = racer->pos.x - gPathEdgeA[gPathCurPoint].x;
        gPathScratchOfs.z = racer->pos.z - gPathEdgeA[gPathCurPoint].z;
        racer->flags &= ~0x800;
    }
    if ((gPathSegProgress = VecDotXZ(&gPathScratchDir, &gPathScratchOfs)) < 0.0f) {
        PathStepPoint(racer);
        RacerCheckOvertake(racer);
        prev = racer->prevPathPoint;
        cur = racer->pathPoint;
        gPathCurPoint = cur;
        gPathPrevPoint = prev;
        racer->pathDist = gCurPath->dist[prev] + gCurPath->baseDist;
        if (racer->lap < 0) {
            if (racer->pathDist == gStartLineDist) {
                RacerCountLap(racer);
            }
        } else if (racer->pathDist == gFinishLinePos && RacerCountLap(racer) != 0) {
            RacerFinish(racer);
        }
    }
    gPathScratchOfs.x = gPathEdgeB[gPathPrevPoint].x + gPathEdgeA[gPathPrevPoint].x;
    gPathScratchOfs.z = gPathEdgeB[gPathPrevPoint].z + gPathEdgeA[gPathPrevPoint].z;
    gPathScratchDir.x = ((gPathEdgeB[gPathCurPoint].x + gPathEdgeA[gPathCurPoint].x) - gPathScratchOfs.x) * 0.5f;
    gPathScratchDir.z = ((gPathEdgeB[gPathCurPoint].z + gPathEdgeA[gPathCurPoint].z) - gPathScratchOfs.z) * 0.5f;
    gPathScratchOfs.x = racer->pos.x - gPathScratchOfs.x * 0.5f;
    gPathScratchOfs.z = racer->pos.z - gPathScratchOfs.z * 0.5f;
    gPathScratchDir.x = AngleSinCosLerp(AngleAtan2Lerp(gPathScratchDir.x, gPathScratchDir.z), &gPathScratchDir.z);
    gPathSegProgress = gPathScratchDir.x * gPathScratchOfs.x + gPathScratchDir.z * gPathScratchOfs.z;
    len = gCurPath->dist[gPathCurPoint] - gCurPath->dist[gPathPrevPoint];
    if (len < gPathSegProgress) {
        gPathSegProgress = len;
    }
    racer->progress = racer->pathDist + gPathSegProgress;
}

/* Find the path point nearest the racer (midpoint of the left/right edge
   points), set the neighbour index for the travel direction, step the racer
   along the path until the index settles, then set its heading from the
   path. The heading's second term pairs left[prev] with right[index], as in
   retail. */
void PathSnapNearest(Racer *racer)
{
    float best;
    float dx;
    float dz;
    float distSq;
    s32 i;
    s32 j;
    s32 n;
    TrackPath *path;
    s32 unused[2]; /* retail frame is 8 bytes larger */

    best = 1e11f;
    n = gNumPaths;
    i = 0;
    racer->path = 0;
    if (n > 0) {
        do {
            path = gPaths[i];
            for (j = 1; j < path->count - 2; j++) {
                dx = racer->pos.x - (path->left[j].x + path->right[j].x) * 0.5f;
                dz = racer->pos.z - (path->left[j].z + path->right[j].z) * 0.5f;
                distSq = dx * dx + dz * dz;
                if (distSq < best) {
                    best = distSq;
                    racer->pathPoint = j;
                    racer->path = path;
                }
            }
            i++;
        } while (i < n);
    }
    if (gPathDirection == 1) {
        TrackPath *racerPath = racer->path;

        racer->prevPathPoint = racer->pathPoint - 1;
        if (racer->pathPoint >= racerPath->count - 10) {
            racer->pathBranch = gPathBranchCounter++ % racerPath->nextCount;
        }
    } else {
        racer->prevPathPoint = racer->pathPoint + 1;
        if (racer->pathPoint < 11) {
            racer->pathBranch = gPathBranchCounter++ % racer->path->prevCount;
        }
    }
    i = -1;
    while (i != racer->pathPoint) {
        i = racer->pathPoint;
        PathSelectCurrent(racer);
        racer->pathDist = gCurPath->dist[racer->prevPathPoint] + gCurPath->baseDist;
        PathUpdateProgress(racer);
    }
    dx = ((racer->path->left[racer->pathPoint].x + racer->path->right[racer->pathPoint].x) - (racer->path->left[racer->prevPathPoint].x + racer->path->right[racer->pathPoint].x)) * 0.5f;
    dz = ((racer->path->left[racer->pathPoint].z + racer->path->right[racer->pathPoint].z) - (racer->path->left[racer->prevPathPoint].z + racer->path->right[racer->pathPoint].z)) * 0.5f;
    racer->angle[1] = AngleAtan2Lerp(dx, dz);
}

/* Place the racers on the starting grid. Finds the track point nearest
 * pos, then lays the grid out backwards from it, two abreast, 2560 units
 * per row, dropping each car onto the ground. Note: when no ground is found
 * the fallback height interpolates with f after f was reused for the row
 * distance; retail does the same. The second pass assigns starting places
 * and the rank table. */
void RacerPlaceOnGrid(s32 *pos)
{
    s32 hit[4];
    float dirZ;
    s32 found;
    s32 kind;
    float f = 1e11f;
    TrackPath *path;
    s32 i;
    s32 j;
    s32 n;
    s32 near;
    s32 k;
    float dx;
    float dz;
    float distSq;
    float dirX;
    s32 slot;
    s32 row;
    s32 cell;
    Racer *racer;

    path = 0;
    n = gNumPaths;
    for (slot = 0; slot < n; slot++) {
        TrackPath *candidate = gPaths[slot];
        for (j = 1; j < candidate->count - 2; j++) {
            dx = pos[0] - candidate->left[j].x;
            dz = pos[1] - candidate->left[j].z;
            distSq = dx * dx + dz * dz;
            if (distSq < f) {
                near = j;
                f = distSq;
                path = candidate;
            }
        }
    }
    if (gPathDirection == 1) {
        k = near - 1;
    } else {
        k = near + 1;
    }
    dirX = AngleSinCos(AngleAtan2(path->left[near].x - path->left[k].x,
                                       path->left[near].z - path->left[k].z), &dirZ);
    cell = gTrackStartSection;
    for (i = gNumRacers - 1; i >= 0; i--) {
        racer = &gRacers[i];
        slot = gNumRacers - 1 - i;
        dx = FloatRecipSafe(2.0f);
        row = slot / 2;
        f = (slot - row * 2) * dx;
        f += dx / 2.0f;
        racer->laneTarget = f;
        racer->pos.x = path->right[near].x * f + path->left[near].x * (1.0f - f);
        racer->pos.z = path->right[near].z * f + path->left[near].z * (1.0f - f);
        f = row * 5 * 512;
        kind = -1;
        found = 0;
        racer->section = cell;
        dx = f * dirX;
        dz = f * dirZ;
        racer->pos.x -= dx;
        racer->pos.z -= dz;
        racer->pos.y = CollGroundHeight(racer->pos.x, racer->pos.z, &racer->section, hit, (TrackItem **)&found, &kind); /* found is a word local */
        if (racer->pos.y == 1.1754942e-38f) {
            racer->pos.y = path->right[near].y * f + path->left[near].y * (1.0f - f);
        }
        racer->pos.y -= racer->body->dims[1] * 1.25f;
        racer->pos.y += racer->body->rearY;
        PathSnapNearest(racer);
        racer->roadPos = PathRoadFraction(racer);
        MtxEulerTransAndInv(racer->body->angle, &racer->pos.x, gRacerMatrices + racer->index, gRacerInvMtx + racer->index);
        gRacerMtxPtrs[racer->index] = gRacerMatrices + racer->index;
        gRacerInvMtxPtrs[racer->index] = gRacerInvMtx + racer->index;
        cell = racer->section;
    }
    for (i = 0; i < gNumRacers; i++) {
        racer = &gRacers[i];
        racer->place = gNumRacers - 1 - i;
        racer->aiState = racer->aiState | (racer->place << 24) | 0xFF0000;
        gRacersByPlace[racer->place] = racer;
        PathSelectCurrent(racer);
        if (gAiPacing != 0 && !(racer->flags & 1)) {
            racer->speedBonus = gAiPaceTable[racer->place].speedBonus + gAiDifficultyPace[gAiDifficulty].bias;
            racer->torqueScale = gAiPaceTable[racer->place].torqueScale + gAiDifficultyPace[gAiDifficulty].bias;
            if (gAiDifficulty >= 3 && racer->place == 0) {
                racer->speedBonus += -0.02f;
                racer->torqueScale += -0.02f;
            }
            if (gGameMode == 1) {
                if (racer->place == 7) {
                    racer->aiState &= 0xFF00FFFF;
                }
                racer->speedBonus = gAiPaceTable[0].speedBonus + gAiDifficultyPace[gAiDifficulty].bias;
                racer->torqueScale = gAiPaceTable[0].torqueScale + gAiDifficultyPace[gAiDifficulty].bias;
            }
        }
        if (gCurPath->dist[near] + gCurPath->baseDist >= gStartLineDist) {
            RacerCountLap(racer);
        }
    }
    gNextCheckpoint = 0;
    gCheckpointBonusIdx = 0;
}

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
                if (racer->torqueScale < gRacer0TorqueScale) {
                    racer->torqueScale = gRacer0TorqueScale * 0.85f;
                }
                if (racer->speedBonus < gRacer0SpeedBonus) {
                    racer->speedBonus = gRacer0SpeedBonus * 0.85f;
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
    if ((gRacers[0].flags & 0x400001) == 0x400001 && gAiPacing != 0) {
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

/* Appears to be automatic gear selection: ctrl->gear (1..4) is
   stepped by two threshold tables against racer->wheelRpm;
   flags 0x2000/0x400 mark up/down steps. */
void AiAutoShift(Racer *racer, RacerControls *ctrl)
{
    u32 flags = racer->wheel[2].flags | racer->wheel[3].flags;

    if (ctrl->gear == 0) {
        ctrl->gear = 1;
    }
    if (flags & 0xC0000000) {
        s32 gear = ctrl->gear;
        float speed = racer->wheelRpm;

        if (gear < 4 && gAiShiftUpRpm[gear] < speed) {
            ctrl->gear = gear + 1;
            racer->flags |= 0x2000;
            gear = ctrl->gear;
        }
        if (gear >= 2 && speed < gAiShiftDownRpm[gear]) {
            ctrl->gear = gear - 1;
            racer->flags |= 0x400;
        }
        if (racer->forwardSpeed < 4.0f && racer->longAccel < 8.0f) {
            gear = ctrl->gear;
            if (gear >= 2) {
                ctrl->gear = gear - 1;
                racer->flags |= 0x400;
            }
        }
    }
}

/* AI steering: averages the offset to the racing line over a speed-dependent
   number of path points ahead (gPathEdgeA/gPathEdgeB blended by racer->laneTarget),
   then eases racer->steer toward the signed square of the heading error.
   The two named locals (right, start) are what reproduce retail's register
   choice in the loop setup. */
void AiSteer(Racer *racer)
{
    s32 i;
    s32 k;
    RacerVec3 *right;
    s32 start;
    RacerVec3 *sum;
    float scale;
    float sq;

    gAiLookCount = racer->speed * 0.0340904f;
    if (gAiLookCount > 7) {
        gAiLookCount = 7;
    }
    gAiLookTurnSum = 0.0f;
    start = gAiSteerLookahead[gAiLookCount];
    gAiLookStart = start;
    gAiLookCount++;
    gAiLaneWeightA = 1.0f - racer->laneTarget;
    gAiLaneWeightB = racer->laneTarget;
    right = gPathEdgeB;
    sum = &gAiSteerTarget;
    sum->x = 0.0f;
    sum->z = 0.0f;
    gAiEdgeB = right;
    gAiEdgeA = gPathEdgeA;
    for (i = 0; i < gAiLookCount; i++) {
        k = racer->pathPoint + i + gAiLookStart;
        gAiSteerTarget.x += (gAiLaneWeightA * gAiEdgeA[k].x + gAiLaneWeightB * gAiEdgeB[k].x) - racer->pos.x;
        gAiSteerTarget.z += (gAiLaneWeightA * gAiEdgeA[k].z + gAiLaneWeightB * gAiEdgeB[k].z) - racer->pos.z;
        gAiLookLastPoint = k;
        gAiLookHeading = gCurPath->heading[k];
        if (i == 0) {
            gAiLookHeadingBase = gAiLookHeading;
        } else {
            gAiLookTurnSum += gAiLookHeading - gAiLookHeadingBase;
        }
    }
    scale = FloatRecipSafe(gAiLookCount);
    gAiSteerTarget.x *= scale;
    gAiSteerTarget.z *= scale;
    racer->turnAhead = gAiLookTurnSum * scale;
    gAiEdgeA = &gPathEdgeA[racer->pathPoint] + 1;
    gAiEdgeB = &gPathEdgeB[racer->pathPoint] + 1;
    gAiSteerTarget.x = gAiSteerTarget.x * 0.55f + ((gAiLaneWeightA * gAiEdgeA->x + gAiLaneWeightB * gAiEdgeB->x) - racer->pos.x) * 0.45f;
    gAiSteerTarget.z = gAiSteerTarget.z * 0.55f + ((gAiLaneWeightA * gAiEdgeA->z + gAiLaneWeightB * gAiEdgeB->z) - racer->pos.z) * 0.45f;
    gAiSteerAngleErr = AngleAtan2Lerp(gAiSteerTarget.x, gAiSteerTarget.z) - MathAngleFromFloat(&racer->angle[1]);
    scale = gAiSteerAngleErr * 8.679926e-9f;
    sq = (scale < 0.0f) ? scale * -scale : scale * scale;
    racer->steer += (sq - racer->steer) * 0.33f;
    if (racer->steer > 1.0f) {
        racer->steer = 1.0f;
    } else if (racer->steer < -1.0f) {
        racer->steer = -1.0f;
    }
}

/* Picks a free lane for a racer from the lane-occupancy table. The |gap|
   step is written in both arms of the flag test (GCC cross-jumps them, and
   the extra definition keeps retail's copy into gap), and the backward search
   is a guarded do-while with gap set after the entry test, which places the
   gap setup after the index shift as in retail. hit/bestd and cur/lane-index
   share variables as in retail. */

/* Pick a target lane for `racer`: split the road width at the racer's path
   point into lanes, mark the lanes of racers within 3200 progress units
   (only those ahead unless either flag allows), then aim for the nearest
   free run of lanes next to the current one. */
void AiPickLane(Racer *racer)
{
    Racer *other;
    float dx;
    float dz;
    s32 laneCount;
    s32 lastLane;
    s32 i;
    s32 gap;
    s32 hit;
    s32 cur;
    s32 best;
    s32 last;
    s32 k;
    float lane;

    dx = gPathEdgeA[racer->pathPoint].x - gPathEdgeB[racer->pathPoint].x;
    dz = gPathEdgeA[racer->pathPoint].z - gPathEdgeB[racer->pathPoint].z;
    laneCount = (dx * dx + dz * dz) * 1.695421e-6f;
    if (laneCount >= 15) {
        laneCount = 14;
    } else if (laneCount <= 0) {
        laneCount = 1;
    }
    lastLane = laneCount - 1;
    hit = 0;
    if (lastLane > 0) {
        for (i = 0; i < laneCount; i++) {
            gAiLaneOccupied[i] = 0;
        }
        for (i = 0; i < gNumRacers; i++) {
            other = &gRacers[i];
            if (other == racer) {
                continue;
            }
            gap = other->progress - racer->progress;
            if (!(racer->flags & 0x200000)) {
                if (!(other->flags & 0x100000)) {
                    if (gap < -256) {
                        continue;
                    }
                }
                gap = gap < 0 ? -gap : gap;
            } else {
                gap = gap < 0 ? -gap : gap;
            }
            if (gap < 3200) {
                hit = 1;
                cur = other->roadPos * lastLane;
                gAiLaneOccupied[cur] = 1;
            }
        }
    }
    best = -1;
    if (hit) {
        lane = racer->roadPos;
        hit = 15;
        cur = lane * lastLane;
        last = 0;
        for (i = cur; i < laneCount; i++) {
            k = i - cur;
            if (gAiLaneOccupied[i] == 0) {
                if (k < hit) {
                    hit = k;
                    best = i;
                    last = best;
                } else {
                    last = i;
                }
            } else if (best >= 0) {
                break;
            }
        }
        i = cur - 1;
        if (i >= 0) {
            gap = cur - i;
            do {
                if (gAiLaneOccupied[i] == 0) {
                    if (gap < hit) {
                        hit = gap;
                        best = i;
                        last = best;
                    } else if (best < cur) {
                        last = i;
                    } else {
                        break;
                    }
                } else if (hit < gap) {
                    break;
                }
                gap++;
                i--;
            } while (i >= 0);
        }
        if (best >= 0) {
            last = (last - best) >> 1;
            best += last;
            racer->laneTarget = best * FloatRecipSafe(lastLane);
        } else {
            racer->laneTarget = lane;
        }
        return;
    }
    if (racer->laneTarget >= 0.5f) {
        racer->laneTarget = 0.75f;
    } else {
        racer->laneTarget = 0.25f;
    }
}

/* 2026-10-22 (pass 29): exact (1,008 bytes, no padding marker). Keys:
 * - aiState is not volatile (retail puts the stores in branch delay slots);
 *   the gAiPacing case stores in both arms, so the mode test reloads it.
 * - ref and the later racer pointers are one variable (other, retail t0).
 * - The progress-gap limit reuses `place` (dead there), so it shares a3.
 * - The 0x3F place resets compute `(x << 24) | 0x3F` into placeBits first (fold
 *   would otherwise reassociate the constant onto the masked bits).
 * - Separate locals for the pre-store place read, the |0x80000000 value
 *   and its counter-cleared copy; `++place << 24` for the last-place write.
 * - The ahead-range test is a nested if on other = gRacersByPlace[racer->place + 1]. */

/* Update the AI racer's position flags in `aiState`: bit 31 when it gained a
   place, bits 30/29/28 for near-leader, near-ahead and near-behind tests,
   bits 24-27 its last place, bits 8-15 and 0-7 hold-off counters. */
void AiUpdatePlaceBits(Racer *racer)
{
    Racer *other;
    u32 state;
    u32 old;
    u32 stateBits;
    s32 place;
    s32 n;
    s32 cur;
    u32 gained;
    s32 cleared;
    s32 placeBits;
    s32 gap;
    s32 counter;

    other = &gRacers[gPlayerRacers[0]];
    old = racer->aiState;
    place = (old >> 24) & 0xF;
    if (gAiPacing != 0) {
        if (place >= racer->place) {
            racer->aiState = old | 0x20000000;
        } else {
            racer->aiState = old | 0x10000000;
        }
        if (gGameMode == 1) {
            racer->aiState |= 0x10000000;
        }
        return;
    }
    if (gNumPlayers == 2 && gRacers[gPlayer2Racer].place > other->place) {
        other = &gRacers[gPlayer2Racer];
    }
    if (gGameMode == 3 && gLinkSession == 0) {
        n = other->place;
        if (n >= gNumRacers - 1 && (n - 1 == racer->place || n - 2 == racer->place)) {
            state = racer->aiState & ~0x40000000;
            racer->aiState = state;
            place = 0x2580;
            if (n - 1 == racer->place) {
                place = 0x12C0;
            }
            gap = racer->progress - other->progress;
            if ((place < gap) & (gap > 0)) {
                racer->aiState = state | 0x40000000;
                return;
            }
        }
    }
    place = (racer->aiState >> 24) & 0xF;
    cur = racer->place;
    state = racer->aiState & 0x7FFFFFFF;
    racer->aiState = state;
    if (cur != place) {
        if (place >= racer->place) {
            stateBits = state & 0xFF0000;
            placeBits = (racer->place << 24) | 0x3F;
            racer->aiState = placeBits | stateBits;
        } else {
            gained = state | 0x80000000;
            counter = (s32)(gained & 0xFF00) >> 8;
            cleared = gained & 0xFFFF00FF;
            racer->aiState = cleared;
            if (counter != 0) {
                counter--;
                if (counter == 0) {
                    other = gRacersByPlace[racer->place - 1];
                    if (!(other->flags & 1)) {
                        racer->aiState = (cleared & 0xF0FFFFFF) | (++place << 24);
                    }
                }
                racer->aiState = racer->aiState | (counter << 8);
            } else {
                racer->aiState = cleared | 0xFF00;
            }
        }
        return;
    }
    if (place > 0) {
        other = gRacersByPlace[place - 1];
        gap = other->progress - racer->progress;
        if ((gap <= 0x4E1FF || (other->flags & 1)) && (gap >= 0x3201 || racer->section >= gTrackFinishSection - 2)) {
            racer->aiState = state | 0x10000000;
        } else {
            racer->aiState &= ~0x10000000;
        }
    } else {
        other = gRacersByPlace[place + 1];
        gap = racer->progress - other->progress;
        if ((racer->section >= gTrackFinishSection - 2) & (gap < 0xC80)) {
            racer->aiState = state | 0x10000000;
        } else {
            racer->aiState = state & ~0x10000000;
        }
    }
    if (racer->place < gNumRacers - 1) {
        other = gRacersByPlace[racer->place + 1];
        gap = racer->progress - other->progress;
        if (gap >= 0x3201 && gap <= 0x4E1FF && racer->section < gTrackFinishSection - 2) {
            racer->aiState |= 0x20000000;
        } else {
            racer->aiState &= ~0x20000000;
        }
    } else {
        racer->aiState &= ~0x20000000;
    }
    stateBits = racer->aiState;
    if (!(stateBits & 0x30000000)) {
        counter = stateBits & 0xFF;
        if (counter != 0) {
            counter--;
            racer->aiState = (stateBits & ~0xFF) | counter;
        } else if (racer->place != 0) {
            stateBits = stateBits & 0xFF0000;
            placeBits = ((racer->place - 1) << 24) | 0x3F;
            racer->aiState = placeBits | stateBits;
        }
    }
}

/* CPU racer throttle. Picks a mode from the race situation (1: push
 * harder, 2: ease off), moves the aggression byte (aiState bits 16-23) by
 * it, then scales the throttle by aggression, turnAhead and grip. Retail
 * reads the freshly cleared brake field back as its 0.0 constant. */
void AiThrottle(Racer *racer)
{
    s32 mode = 0;
    s32 i;
    s32 found;
    s32 aggr;
    float speed;
    float scale;
    float turnFactor;

    if (gAiPacing != 0) {
        mode = AiPaceMode(racer);
    } else if (racer->aiState & 0x40000000) {
        if (racer->forwardSpeed > 136.888885f) {
            mode = 2;
        }
    } else if (racer->aiState & 0x80000000) {
        mode = 1;
    } else if (racer->aiState & 0x30000000) {
        if (racer->place > 0) {
            found = 0;
            for (i = racer->place - 1; i >= 0; i--) {
                if (gRacersByPlace[i]->flags & 1) {
                    found++;
                    break;
                }
            }
            if (found != 0) {
                if (racer->aiState & 0x10000000) {
                    mode = 1;
                } else if (racer->forwardSpeed > 136.888885f) {
                    mode = 2;
                }
            } else if (racer->section >= gTrackFinishSection - 2 && (racer->aiState & 0x10000000)) {
                mode = 1;
            } else if (!(racer->aiState & 0x20000000)) {
                mode = 1;
            } else if (racer->forwardSpeed > 136.888885f) {
                mode = 2;
            }
        } else if (racer->forwardSpeed > 136.888885f) {
            mode = 2;
        }
    } else if (racer->place > 0) {
        Racer *ahead = gRacersByPlace[racer->place - 1];
        if (racer->forwardSpeed < ahead->forwardSpeed * 0.98f) {
            mode = 1;
        } else if (racer->forwardSpeed > ahead->forwardSpeed * 1.02f) {
            mode = 2;
        }
    } else {
        mode = 1;
    }
    aggr = (racer->aiState >> 16) & 0xFF;
    if (mode == 1) {
        aggr += 8;
        if (aggr >= 0x100) {
            aggr = 0xFF;
        }
    } else if (mode == 2) {
        aggr--;
        if (aggr < 0) {
            aggr = 0;
        }
    } else if (racer->forwardSpeed < 136.888885f) {
        aggr++;
        if (aggr >= 0x100) {
            aggr = 0xFF;
        }
    }
    speed = racer->forwardSpeed;
    racer->brake = 0.0f;
    scale = aggr / 255.0f;
    racer->aiState = (racer->aiState & 0xFF00FFFF) | (aggr << 16);
    if (speed < racer->brake) {
        speed = -speed;
    }
    if (racer->grip[0] < 0.3f) {
        if (speed > 177.955551f) {
            turnFactor = racer->brake;
            if (racer->grip[0] < 0.2f) {
                racer->brake = 1.0f;
            }
            goto done; /* retail block order: the && if/else form is a word longer */
        }
    }
    {
        turnFactor = racer->turnAhead / 402653184.0f;
        if (turnFactor < 0.0f) {
            turnFactor = -turnFactor;
        }
        if (turnFactor > 1.0f) {
            turnFactor = 1.0f;
        }
        turnFactor = 1.0f - turnFactor;
        if (turnFactor > 0.8f) {
            turnFactor = 1.0f;
        } else if (speed > 177.955551f) {
            if (racer->grip[0] < 0.5f) {
                turnFactor *= racer->grip[0];
            }
        } else {
            turnFactor = 1.0f;
        }
    }
done:
    racer->throttle = gAiThrottleScale * scale * turnFactor;
    if (racer->throttle > 1.0f) {
        racer->throttle = 1.0f;
        if (racer->nitroTimer == 0) {
            if ((racer->nitroCount << 16) >= gFinishLinePos - racer->progress
                || (racer->nitroCount >= 3 && gRacersByPlace[0]->progress - racer->progress > 0xFFFF)) {
                RacerRequestNitro(racer);
            }
        }
    }
    if (gGameMode == 1) {
        racer->throttle = 2.0f;
    }
}

/* Per-frame AI driving: gears, steering, lane choice, place bits, throttle. */
void AiControl(Racer *racer)
{
    AiAutoShift(racer, (RacerControls *)&racer->steer);
    AiSteer(racer);
    AiPickLane(racer);
    AiUpdatePlaceBits(racer);
    AiThrottle(racer);
}

/* Derive two coefficients from the square of gDifficulty. */
void AiInitCatchUp(void)
{
    float squared = gDifficulty * gDifficulty;
    gCatchUpBase = squared * 0.19999999f + 0.75f;
    gCatchUpGain = squared * -0.17000002f + 0.27f;
}

/* Smoothing of gAiThrottleScale from the flagged racer's place (392 bytes).
 * Matching notes:
 * - The places table is gRacersByPlace, indexed from 0 (gRacersByPlace[i] in the
 *   loop, [0], [1], [n - 1], [n - 2] after it), as in RacerPlaceOnGrid and
 *   AiThrottle. Read with a 1-based view at 0x80105FA4, CSE anchors the
 *   post-loop accesses on its [1]; with gRacersByPlace, `last =
 *   gRacersByPlace[n - 1]` is expanded first and its address
 *   (const (plus gRacersByPlace -4)) becomes the anchor (retail's la 0x80105FA4,
 *   lw 4/8). A CONST anchor is not folded back by cse2, a SYMBOL_REF one is.
 * - The frame's `vars= 16` comes from two phantom pseudos (combine's
 *   `(use reg)` at a CODE_LABEL; see the m2c notes). */

/* Smooth gAiThrottleScale toward gCatchUpBase plus a term from where the racer with
   flag bit 0 sits between the leader and the last-placed racer (by
   progress); outside mode 3 it is 1.0. */
void AiUpdateCatchUp(void)
{
    if (gAiPacing == 0 && gGameMode == 3 && gCatchUpDisabled == 0) {
        Racer *flagged;
        Racer *front;
        Racer *back;
        Racer *first;
        Racer *last;
        s32 i;
        float fraction;

        for (i = 0; i < gNumRacers; i++) {
            flagged = gRacersByPlace[i];
            if (flagged->flags & 1) {
                break;
            }
        }
        last = gRacersByPlace[gNumRacers - 1];
        first = gRacersByPlace[0];
        front = first;
        back = last;
        if (flagged->place == 0) {
            front = gRacersByPlace[1];
        } else if (flagged->place >= gNumRacers - 1) {
            back = gRacersByPlace[gNumRacers - 2];
        }
        fraction = FloatRecipSafe((float)front->progress - (float)back->progress + 6400.0f);
        fraction *= (float)flagged->progress - ((float)back->progress + 3200.0f);
        gAiThrottleScale = gAiThrottleScale * 0.5f + (gCatchUpBase + fraction * gCatchUpGain) * 0.5f;
    } else {
        gAiThrottleScale = 1.0f;
    }
}

/* For every racer: place its four wheels in the world through its
   orientation matrix (front pair relative to the body's front axle, rear
   pair to the rear axle), convert its three angles into the body, and
   call RacerSyncBody. */
void RacerUpdateWheels(void)
{
    s32 i;
    Racer *racer;
    RacerBody *body;
    float *mtx;
    float axleOfs;

    for (i = 0; i < gNumRacers; i++) {
        racer = &gRacers[i];
        body = racer->body;
        mtx = gRacerMatrices[racer->index].m[0];
        axleOfs = mtx[2] * body->frontZ + racer->pos.x;
        racer->wheel[0].worldPos.x = mtx[0] * racer->wheel[0].localX + mtx[1] * (racer->wheel[0].localY - body->frontY) + axleOfs;
        racer->wheel[1].worldPos.x = mtx[0] * racer->wheel[1].localX + mtx[1] * (racer->wheel[1].localY - body->frontY) + axleOfs;
        axleOfs = mtx[6] * body->frontZ + racer->pos.y;
        racer->wheel[0].worldPos.y = mtx[4] * racer->wheel[0].localX + mtx[5] * (racer->wheel[0].localY - body->frontY) + axleOfs;
        racer->wheel[1].worldPos.y = mtx[4] * racer->wheel[1].localX + mtx[5] * (racer->wheel[1].localY - body->frontY) + axleOfs;
        axleOfs = mtx[10] * body->frontZ + racer->pos.z;
        racer->wheel[0].worldPos.z = mtx[8] * racer->wheel[0].localX + mtx[9] * (racer->wheel[0].localY - body->frontY) + axleOfs;
        racer->wheel[1].worldPos.z = mtx[8] * racer->wheel[1].localX + mtx[9] * (racer->wheel[1].localY - body->frontY) + axleOfs;
        axleOfs = mtx[2] * body->rearZ + racer->pos.x;
        racer->wheel[2].worldPos.x = mtx[0] * racer->wheel[2].localX + mtx[1] * (racer->wheel[2].localY - body->rearY) + axleOfs;
        racer->wheel[3].worldPos.x = mtx[0] * racer->wheel[3].localX + mtx[1] * (racer->wheel[3].localY - body->rearY) + axleOfs;
        axleOfs = mtx[6] * body->rearZ + racer->pos.y;
        racer->wheel[2].worldPos.y = mtx[4] * racer->wheel[2].localX + mtx[5] * (racer->wheel[2].localY - body->rearY) + axleOfs;
        racer->wheel[3].worldPos.y = mtx[4] * racer->wheel[3].localX + mtx[5] * (racer->wheel[3].localY - body->rearY) + axleOfs;
        axleOfs = mtx[10] * body->rearZ + racer->pos.z;
        racer->wheel[2].worldPos.z = mtx[8] * racer->wheel[2].localX + mtx[9] * (racer->wheel[2].localY - body->rearY) + axleOfs;
        racer->wheel[3].worldPos.z = mtx[8] * racer->wheel[3].localX + mtx[9] * (racer->wheel[3].localY - body->rearY) + axleOfs;
        body->angle[0] = MathAngleFromFloat(&racer->angle[0]);
        body->angle[1] = MathAngleFromFloat(&racer->angle[1]);
        body->angle[2] = MathAngleFromFloat(&racer->angle[2]);
        RacerSyncBody(racer, body);
    }
}

/* Stop the racer: first gear (flag 0x400 if it changes), throttle 0, full
   brake, steer full toward the road centre from roadPos, then 140 frames
   later RacerStopControlStep straightens the wheel. */
void RacerStopControl(Racer *racer)
{
    if (racer->gear != 1) {
        racer->flags |= 0x400;
    }
    racer->gear = 1;
    racer->throttle = 0;
    racer->brake = 1.0f;
    if (racer->roadPos < 0.5f) {
        racer->steer = 1.0f;
    } else {
        racer->steer = -1.0f;
    }
    racer->controlTimer = 140;
    racer->controlFunc = RacerStopControlStep;
}

/* Damp racer->steer by 0.8 while controlTimer is clear; once its magnitude
   drops below 0.1, zero it and clear controlFunc. */
void RacerStopControlStep(Racer *racer)
{
    if (racer->controlTimer == 0) {
        float damped = racer->steer * 0.8f;

        racer->steer = damped;
        if ((damped < 0.0f ? -damped : damped) < 0.1f) {
            racer->steer = 0.0f;
            racer->controlFunc = 0;
        }
    }
}

/* Per-frame racer task: after AiUpdateCatchUp, set gPhysicsSubsteps (frame
   ticks, capped at 4) and gPhysicsStep = 1, then for every racer run down
   controlTimer (only once gRaceStarted is set; flags 0xC00000 clear when it
   expires), nitroTimer (undoing the nitro tuning on expiry) and helmetValue,
   clear flag 0x2000, call PathSelectCurrent and controlFunc (unless flag
   0x40000000), and zero the throttle of flag 0x200 racers. */
void RacerControlTask(void)
{
    s32 i;
    Racer *racer;

    AiUpdateCatchUp();
    gPhysicsSubsteps = gFrameTicks;
    gPhysicsStep = 1.0f;
    if (gFrameTicks > 4) {
        gPhysicsSubsteps = 4;
    }
    for (i = 0; i < gNumRacers; i++) {
        racer = &gRacers[i];
        if (gRaceStarted != 0 && racer->controlTimer != 0) {
            racer->controlTimer -= gFrameTicks;
            if (racer->controlTimer < 0) {
                racer->controlTimer = 0;
            }
        }
        if ((racer->flags & 0xC00000) && racer->controlTimer == 0) {
            racer->flags &= ~0xC00000;
        }
        racer->flags &= ~0x2000;
        if (racer->nitroTimer != 0) {
            racer->nitroTimer -= gFrameTicks;
            if (racer->nitroTimer <= 0) {
                racer->nitroTimer = 0;
                racer->torqueScale -= 0.67f;
                racer->boost -= 0.3f;
                racer->gripScale += 0.15f;
                racer->driveRatio = racer->baseDriveRatio;
            }
        }
        if (racer->helmetValue != 0) {
            racer->helmetValue -= gFrameTicks;
            if (racer->helmetValue < 0) {
                racer->helmetValue = 0;
            }
        }
        PathSelectCurrent(racer);
        if (!(racer->flags & 0x40000000) && racer->controlFunc != 0) {
            racer->controlFunc(racer);
        }
        if (racer->flags & 0x200) {
            racer->throttle = 0;
        }
    }
    TaskSetNext(TASK_CTX(u32)[1], 1);
}

/* Per-frame player physics task. Advances the idle-rpm wobble (gIdleRpmWobble),
   handles the catch-up mode (gCatchUpActive: picks the first active player in
   gRacersByPlace as leader and computes each trailing player's boost into
   catchUpBoost), then for every player saves the previous position, runs the
   physics step with the boost temporarily applied to the tuning fields,
   and fires lap/checkpoint callbacks when wheel[0]/[1].cell change. */
void RacerPhysicsTask(void)
{
    s32 i;
    Racer *racer;

    gPhysicsTaskUnused = 0;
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
        racer = &gRacers[i];
        racer->prevPos = racer->pos;
    }
    for (i = 0; i < gNumRacers; i++) {
        racer = &gRacers[i];
        if (gCatchUpActive != 0 && !(racer->flags & 8) && gLeadHuman != 0) {
            if ((gCatchUpWork = gLeadHuman->progress - racer->progress) < 0.0f) {
                gCatchUpWork = 0.0f;
            }
            if ((gCatchUpWork *= 2.6041667e-5f) > 1.0f) {
                gCatchUpWork = 1.0f;
            }
            if (gAiPacing == 0 && !(racer->flags & 1)) {
                gCatchUpWork *= gDifficulty * 0.65f + 0.35f;
            }
            if ((gCatchUpWork -= racer->catchUpBoost) < 0.0f) gCatchUpWork *= 0.01f; else gCatchUpWork *= 0.3f;
            racer->catchUpBoost += gCatchUpWork;
        } else {
            racer->catchUpBoost = 0.0f;
        }
        gPrevCheckpointA = racer->wheel[0].cell;
        gPrevCheckpointB = racer->wheel[1].cell;
        PathSelectCurrent(racer);
        gCatchUpWork = racer->catchUpBoost;
        racer->torqueScale += gCatchUpWork * 0.1f;
        racer->boost += gCatchUpWork * 0.3f;
        racer->droopRate += gCatchUpWork * 0.25f;
        racer->gripScale -= gCatchUpWork * 0.2f;
        if (gAiPacing == 0) {
            racer->speedBonus += gCatchUpWork * ((1.0f - gArcadeDifficultyFrac) * 7.822222f + 62.577778f);
        }
        if (racer->physicsFunc != 0) {
            racer->physicsFunc(racer);
        }
        racer->torqueScale -= gCatchUpWork * 0.1f;
        racer->boost -= gCatchUpWork * 0.3f;
        racer->droopRate -= gCatchUpWork * 0.25f;
        racer->gripScale += gCatchUpWork * 0.2f;
        if (gAiPacing == 0) {
            racer->speedBonus -= gCatchUpWork * ((1.0f - gArcadeDifficultyFrac) * 7.822222f + 62.577778f);
        }
        PathUpdateProgress(racer);
        racer->roadPos = PathRoadFraction(racer);
        racer->body->progress = racer->pathDist;
        if (!(racer->flags & 8)) {
            if (gPrevCheckpointA != racer->wheel[0].cell) {
                RacerCheckCheckpoint(racer, racer->wheel[0].cell);
                if (gPrevCheckpointA > racer->wheel[0].cell && (racer->flags & 0x100)) {
                    RacerStartWrongWayTurn(racer);
                }
            } else if (gPrevCheckpointB != racer->wheel[1].cell) {
                RacerCheckCheckpoint(racer, racer->wheel[1].cell);
                if (gPrevCheckpointB > racer->wheel[1].cell && (racer->flags & 0x100)) {
                    RacerStartWrongWayTurn(racer);
                }
            }
            if (gTrackSections[racer->section].flags & 8) {
                RacerVelTowardPath(racer);
            }
        }
    }
    TaskSetNext(TASK_CTX(u32)[1], 1);
}

/* Start a wrong-way turn: spin the racer round (spinAngle and yaw rate from its
   heading against the track), reverse a quarter of the velocity when it was going
   backwards, and for a player start the CameraMode1Task with some pad input off. */
void RacerStartWrongWayTurn(Racer *racer)
{
    s32 player = RacerPlayerIndex(racer);
    float angle;

    racer->flags |= 0x10;
    angle = RacerTrackHeadingDiff(racer);
    racer->spinAngle = angle;
    if (angle < 0.0f) {
        racer->angVel.y = -0.36f;
        racer->spinAngle = angle + 360.0f;
    } else {
        racer->angVel.y = 0.36f;
        racer->spinAngle = 360.0f - angle;
    }
    if (racer->flags & 0x800) {
        racer->vel.x *= -0.25f;
        racer->vel.z *= -0.25f;
    }
    if (racer->flags & 2) {
        PlayerTask *task = TaskCreateRaw(CameraMode1Task, 0xC00);

        task->player = player;
        gPadEnableMask &= 0xBF8FFFFF;
    }
}

/* Point the racer's velocity (speed 31.29) at the road centre three path points
   ahead. gXformVertsPtr is borrowed as scratch for the offset. */
void RacerVelTowardPath(Racer *racer)
{
    s32 index = racer->pathPoint + 3;

    gXformVertsPtr->x = (gPathEdgeA[index].x + gPathEdgeB[index].x) * 0.5f - racer->pos.x;
    gXformVertsPtr->z = (gPathEdgeA[index].z + gPathEdgeB[index].z) * 0.5f - racer->pos.z;
    racer->vel.x = AngleSinCosLerp(AngleAtan2Lerp(gXformVertsPtr->x, gXformVertsPtr->z), &racer->vel.z) * 31.288889f;
    racer->vel.z *= 31.288889f;
}

/* Pace check for a CPU racer against the player's racer (lead): pick a target fraction from the
   per-slot table gAiPaceTable (column by the 0x10000000/0x20000000 flags),
   add the course bias (or subtract a fixed margin far back), scale by the
   lead's forward speed and compare with this racer's forward speed. Returns
   1 when slower (or under 136.88889), else 2; clears flag bits 28-29.
   Source shape (matched 2026-10-27, pass 44):
   - Every arm ends with its own `bias = lead->forwardSpeed; target *= bias;
     bias = racer->forwardSpeed;`. jump2 cross-jumps those tails into the shared
     code before the compare, which puts all seven arms on a label that
     jump2 itself created; GCC 2.7.2 only searches for other jumps to the
     same label when the label existed when the pass started (jump.c
     `INSN_UID (JUMP_LABEL (insn)) < max_uid`), so the four identical
     slot < count / slot < count + 2 table arms stay separate, as in
     retail. With one shared tail they merge.
   - The seven copies also set the integer allocation: racer (16 refs) outranks
     the C090 index (a2/a3) and lead (8 refs) outranks the C068 index
     (t0/t1).
   - One float, bias, is reused (course bias, far-arm margin, lead and
     racer speed): a variable that dies more than once goes to
     global-alloc after target, which gives retail's f0/f2.
   - count is the max of the two course counts as a conditional
     expression (retail's copy and load order). */

s32 AiPaceMode(Racer *racer)
{
    float bias;
    s32 slot;
    Racer *lead;
    s32 count;
    float target;
    s32 result;
    s32 i;

    slot = RACER_AI_PLACE_BYTE(racer) & 0xF;
    bias = gAiDifficultyPace[gAiDifficulty].bias;
    lead = &gRacers[gPlayerRacers[0]];
    if (gQualifyMode != 0) {
        count = gAiStagePace[gQualifyStage].count;
        bias += gAiStagePace[gQualifyStage].bias;
        if (gAiTrackPace[gTrack].bias < 0.015f) {
            bias -= 0.015f - gAiTrackPace[gTrack].bias;
        }
    } else {
        count = (i = gAiTrackPace[gTrack].count) < gAiDifficultyPace[gAiDifficulty].count ? gAiDifficultyPace[gAiDifficulty].count : i;
        bias += gAiTrackPace[gTrack].bias;
    }
    if (slot < count) {
        if (racer->aiState & 0x10000000) {
            target = gAiPaceTable[slot].target[0] + bias;
            bias = lead->forwardSpeed; target *= bias; bias = racer->forwardSpeed;
        } else {
            target = gAiPaceTable[slot].target[1] + bias;
            bias = lead->forwardSpeed; target *= bias; bias = racer->forwardSpeed;
        }
    } else if (slot < count + 2) {
        if (racer->aiState & 0x10000000) {
            target = gAiPaceTable[slot].target[0] + bias;
            bias = lead->forwardSpeed; target *= bias; bias = racer->forwardSpeed;
        } else {
            target = gAiPaceTable[slot].target[1] + bias;
            bias = lead->forwardSpeed; target *= bias; bias = racer->forwardSpeed;
        }
    } else {
        if (racer->aiState & 0x20000000) {
            target = gAiPaceTable[slot].target[1];
            bias = 0.02f;
            target -= bias;
            bias = lead->forwardSpeed; target *= bias; bias = racer->forwardSpeed;
        } else if (slot + 1 < racer->place) {
            target = gAiPaceTable[slot].target[0];
            bias = 0.02f;
            target -= bias;
            bias = lead->forwardSpeed; target *= bias; bias = racer->forwardSpeed;
        } else {
            target = gAiPaceTable[slot].target[0] + bias;
            bias = 0.04f;
            target -= bias;
            bias = lead->forwardSpeed; target *= bias; bias = racer->forwardSpeed;
        }
    }
    result = 2;
    if (bias < target) {
        result = 1;
    }
    racer->aiState &= 0xCFFFFFFF;
    if (result == 2 && racer->forwardSpeed < 136.88889f) {
        result = 1;
    }
    return result;
}

/* Chain the 200 20-byte AnimState records of gAnimPool into the free list (last one ends it) and empty the active list. Retail walks the pool by byte offset (an index or pointer walk compiles differently). */
void AnimInitPool(void)
{
    AnimState *next=gAnimPoolLast;
    s32 offset=3960;
    do {
        ((AnimState *)((u8 *)gAnimPool+offset))->next=next;
        offset-=20;next--;
    }while(offset>=0);
    gAnimPoolLast->next=0;
    gAnimFreeList=gAnimPool;
    gAnimActiveList=0;
}

/* Start an animation script on an object: take an AnimState from the free list, put it on the active list and set the first model (an alpha op first is applied and skipped). Returns the state, 0 when the pool is empty. */
AnimState *AnimStart(SceneObject *object,s32 *script)
{
    AnimState *entry=gAnimFreeList;
    AnimState *next;
    if(!entry)return 0;
    next=entry->next;
    entry->pc=0;entry->obj=object;
    entry->script=script;entry->next=gAnimActiveList;
    entry->timer=script[1];object->model=(SceneModel *)script[2];
    gAnimActiveList=entry;gAnimFreeList=next;
    if(entry->timer&0x10000000){
        object->alpha=script[2]|0x60000000;
        entry->pc++;
        entry->timer=script[3];object->model=(SceneModel *)script[4];
    }
    return entry;
}

/* Return the active AnimState running on obj, or 0. */
AnimState *AnimFind(SceneObject *obj) {
    AnimState *node = gAnimActiveList;

    while (node != 0) {
        if (node->obj == obj) {
            break;
        }
        node = node->next;
    }

    return node;
}

/* Unlink the first state animating this object from gAnimActiveList and
   push it onto gAnimFreeList; returns the state or NULL. */
AnimState *AnimStop(SceneObject *obj)
{
    AnimState *prev = 0;
    AnimState *node;

    for (node = gAnimActiveList; node != 0; node = node->next) {
        if (node->obj == obj) {
            if (prev == 0) {
                gAnimActiveList = node->next;
            } else {
                prev->next = node->next;
            }
            node->next = gAnimFreeList;
            gAnimFreeList = node;
            break;
        }
        prev = node;
    }
    return node;
}

/* Thread running the gAnimActiveList list of object animation scripts. Each
   op word either waits (adds its value to the timer and then sets the
   object's model to the argument), sets its alpha (0x10000000), jumps
   (0x40000000), frees the object (0x20000000), or ends the script (0). */
void AnimTask(void)
{
    AnimState *anim;
    AnimState *next;
    s32 *cmd;
    s32 *script;
    u32 op;

top:
    anim = gAnimActiveList;
    if (anim == 0) {
        goto wait;
    }
anim:
    if (anim->timer < 0) {
        goto advance;
    }
    if ((anim->timer -= gFrameTicks) > 0) {
        goto advance;
    }
    script = anim->script;
step:
    if (anim->pc < script[0]) {
        anim->pc++;
    }
fetch:
    cmd = &script[anim->pc * 2 + 1];
    op = cmd[0];
    if (op == 0) {
        goto advance;
    }
    if (op & 0x20000000) {
        goto free;
    }
    if (op & 0x10000000) {
        anim->obj->alpha = cmd[1] | 0x60000000;
        anim->pc++;
        goto fetch;
    }
    if (op & 0x40000000) {
        anim->pc = cmd[1];
        goto fetch;
    }
    if ((anim->timer += op) <= 0) {
        goto step;
    }
    anim->obj->model = (SceneModel *)cmd[1];
advance:
    anim = anim->next;
    if (anim != 0) {
        goto anim;
    }
    goto wait;
free:
    next = anim->next;
    ObjFree(anim->obj);
    if (next != 0) {
        anim = next;
        goto anim;
    }
wait:
    TaskWait(0, 1);
    goto top;
}
