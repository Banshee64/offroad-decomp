/* Track object tasks: fly paths, risers, topplers, path leaders and followers,
 * slides, sound zones (0x8002AB20-0x8002F960).
 * One retail object: a pad word follows it. */
/* module: 0x8002AB20 0x8002F960 */
/* kmc-flags: -g */
#include "offroad_object.h"
#include "offroad_draw.h"
#include "offroad_race.h"
#include "offroad_collision.h"
#include "offroad_sound.h"
#include "offroad_types.h"
#include "offroad_dma_matching.h"

extern s32 *gFlyPathPoints[]; /* point list: count, then 4-float points */
extern s32 RaceAnyPlayerPast(s32);
extern float FloatRecipSafe(float);
extern s32 AngleAsinLerp(float);
extern void ObjFlyPathStep(void);
extern s32 gObjGroundNormalPtr;
extern s32 CameraProgressDelta(s32);
extern void ObjFlyPathExit(void), ObjFlySoundTask(void);
extern void ObjFlySoundWait(void);
extern void ObjFlyPathStartTask(void);
extern void ObjFlySoundStop(void);
extern void ObjRiseReset(void);
extern float RandSignedA(void);
extern void ObjRiseDelay(void);
extern void ObjRiseStep(void);
extern s32 *gSpinPathPoints;
extern void ObjSpinPathStep(void);
extern s32 ObjFollowPoints(s32, float);
extern void ObjDelayedFlyWait(void);
extern void ObjFlyStraightStep(void);
extern void ObjCellFlyWait(void);
extern s32 RaceAnyPlayerAtSector(s32);
extern void ObjFlyClimbStep(void);
extern void ObjPathEndAppearStep(void);
extern s32 gPathLeaderDone;
extern RacerVec3 gPathLeaderEndPos;
extern void ObjPathEndEmitterWait(void);
extern void ObjEmitLaunchedPiece(void);
extern u8 gLaunchedPieceTemplate[];
extern void ObjToppleDelay(void);
extern void ObjToppleStep(void);
extern s32 gToppleDebris[], gToppleDebris2[];
extern s32 gObjSheetImageBases[2];
extern float RandSigned(void);
extern void ObjDebrisTask(void), ObjFreeWhenAllPassed(void);
extern s32 *gSpawnerPath;
extern s32 gPathSpawnerSoundTimes[];
extern s32 gPathSpawnerDropTimes[];
extern void ObjPathSpawnerStep(void);
extern s32 ObjFollowKeyframes(s32, float, s32);
extern s32 *gFollowerPathA;
extern void ObjPathFollowerWaitLead(void);
extern s32 *gFollowerPathB;
extern s32 gPathLeaderStarted;
extern void ObjPathFollowerStep(void);
extern s32 *gLeaderPath;
extern void ObjPathLeaderWaitRacer(void);
extern void ObjPathLeaderStep(void);
extern u8 gFxPaletteTable[];
extern void TaskExit(void);
extern void ObjSlideLoopReset(void);
extern void ObjSlideLoopWait(void);
extern s32 RaceAnyPlayerBetween(s32, s32);
extern void ObjSlideLoopStep(void);
extern void ObjMoveForwardStep(void);
extern void ObjReleaseEnd(void);
extern void ObjSoundZoneStep(void);
extern s32 gSoundZone28BSteps;
extern float gOneOver32;
extern void ObjSoundZoneEnd(void);
extern void MusicVolumeRestoreTask(void);
extern void ObjHoverRunWait(void);
extern void ObjHoverRunStep(void);

/* Read as an array: an [0] load stays after the context field stores
   (a plain scalar global load would be scheduled above them). */
void ObjFlyPathStartTask(void)
{
    if (RaceAnyPlayerPast(TASK_CTX(ObjFlyPathCtx)->obj->progress - 0x10680) != 0) {
        ObjFlyPathCtx *context = TASK_CTX(ObjFlyPathCtx);
        u32 section = OBJ_SECTION(context->obj);
        s32 *list;
        s32 count;
        TrackObjPoint *path;
        float segLen;

        context->speed = 156.44444f;
        context->groundHit = 0;
        list = gFlyPathPoints[0];
        context->exitTurn = 0;
        context->soundStarted = 0;
        context->groundKey = -1;
        context->section = section;
        count = *list++;
        context->path = (TrackObjPoint *)list;
        context->idx = 0;
        context->count = count;
        path = context->path;
        context->obj->pos.x = path[0].x;
        context->obj->pos.y = path[0].y + 320.0f;
        context->obj->pos.z = path[0].z;
        gXformVertsPtr->x = path[1].x - path[0].x;
        gXformVertsPtr->y = path[1].y - path[0].y;
        gXformVertsPtr->z = path[1].z - path[0].z;
        segLen = path[1].dist - path[0].dist;
        TASK_CTX(ObjFlyPathCtx)->obj->angle[1] = AngleAtan2Lerp(gXformVertsPtr->x, gXformVertsPtr->z);
        TASK_CTX(ObjFlyPathCtx)->obj->angle[0] = AngleAsinLerp(gXformVertsPtr->y * FloatRecipSafe(segLen));
        TASK_CTX(ObjFlyPathCtx)->obj->angle[2] = 0x1C71C728;
        TASK_CTX(ObjFlyPathCtx)->obj->flags &= ~0x11;
        TaskSetNext((u32)ObjFlyPathStep, 0);
        return;
    }
    TaskSetNext(TASK_CTX(ObjFlyPathCtx)->callback, 1);
}

/* Path-driving object task: projects the object onto the current segment
   of its 16-byte node path (FloatRecipSafe = reciprocal), advances past
   nodes it has overrun, aims the object along the segment, banks it
   (angle[2], clamped to +-40 degrees) toward the average heading change of the
   next nodes, moves it by speed * frame count along its forward vector,
   then updates its ground cell and starts ObjFlySoundTask once when near.
   Hands over to ObjFlyPathExit at the end of the path. */
void ObjFlyPathStep(void)
{
    TrackObjPoint *path;
    float a;
    float overshoot;
    float step;
    s32 i;

    if (TASK_CTX(ObjFlyPathCtx)->idx >= TASK_CTX(ObjFlyPathCtx)->count - 1) {
        TaskSetNext((u32)ObjFlyPathExit, 0);
        return;
    }
    path = TASK_CTX(ObjFlyPathCtx)->path;
    gXformVertsPtr[0].x = path[TASK_CTX(ObjFlyPathCtx)->idx + 1].x - path[TASK_CTX(ObjFlyPathCtx)->idx].x;
    gXformVertsPtr[0].y = path[TASK_CTX(ObjFlyPathCtx)->idx + 1].y - path[TASK_CTX(ObjFlyPathCtx)->idx].y;
    gXformVertsPtr[0].z = path[TASK_CTX(ObjFlyPathCtx)->idx + 1].z - path[TASK_CTX(ObjFlyPathCtx)->idx].z;
    gXformVertsPtr[1].x = TASK_CTX(ObjFlyPathCtx)->obj->pos.x - path[TASK_CTX(ObjFlyPathCtx)->idx].x;
    gXformVertsPtr[1].y = TASK_CTX(ObjFlyPathCtx)->obj->pos.y - 320.0f - path[TASK_CTX(ObjFlyPathCtx)->idx].y;
    gXformVertsPtr[1].z = TASK_CTX(ObjFlyPathCtx)->obj->pos.z - path[TASK_CTX(ObjFlyPathCtx)->idx].z;
    a = path[TASK_CTX(ObjFlyPathCtx)->idx + 1].dist - path[TASK_CTX(ObjFlyPathCtx)->idx].dist;
    overshoot = (gXformVertsPtr[0].x * gXformVertsPtr[1].x + gXformVertsPtr[0].y * gXformVertsPtr[1].y + gXformVertsPtr[0].z * gXformVertsPtr[1].z) * FloatRecipSafe(a) - a;
    if (overshoot >= 0.0f) {
        if (++TASK_CTX(ObjFlyPathCtx)->idx >= TASK_CTX(ObjFlyPathCtx)->count - 1) {
            TaskSetNext((u32)ObjFlyPathExit, 0);
            return;
        }
        while ((a = path[TASK_CTX(ObjFlyPathCtx)->idx + 1].dist - path[TASK_CTX(ObjFlyPathCtx)->idx].dist) <= overshoot) {
            overshoot -= a;
            if (++TASK_CTX(ObjFlyPathCtx)->idx >= TASK_CTX(ObjFlyPathCtx)->count - 1) {
                TaskSetNext((u32)ObjFlyPathExit, 0);
                return;
            }
        }
        gXformVertsPtr[0].x = path[TASK_CTX(ObjFlyPathCtx)->idx + 1].x - path[TASK_CTX(ObjFlyPathCtx)->idx].x;
        gXformVertsPtr[0].y = path[TASK_CTX(ObjFlyPathCtx)->idx + 1].y - path[TASK_CTX(ObjFlyPathCtx)->idx].y;
        gXformVertsPtr[0].z = path[TASK_CTX(ObjFlyPathCtx)->idx + 1].z - path[TASK_CTX(ObjFlyPathCtx)->idx].z;
    }
    TASK_CTX(ObjFlyPathCtx)->obj->angle[1] = AngleAtan2Lerp(gXformVertsPtr[0].x, gXformVertsPtr[0].z);
    TASK_CTX(ObjFlyPathCtx)->obj->angle[0] = AngleAsinLerp(gXformVertsPtr[0].y * FloatRecipSafe(a));
    a = 0.0f;
    if (TASK_CTX(ObjFlyPathCtx)->idx + 3 < TASK_CTX(ObjFlyPathCtx)->count - 1) {
        i = TASK_CTX(ObjFlyPathCtx)->idx - 1;
        if (i > 0) {
            gXformVertsPtr[0].x = path[i + 1].x - path[i].x;
            gXformVertsPtr[0].z = path[i + 1].z - path[i].z;
            a = (float)AngleAtan2Lerp(gXformVertsPtr[0].x, gXformVertsPtr[0].z) - (float)TASK_CTX(ObjFlyPathCtx)->obj->angle[1] + a;
            for (i = 1; i < 3; i++) {
                gXformVertsPtr[0].x = path[TASK_CTX(ObjFlyPathCtx)->idx + i + 1].x - path[TASK_CTX(ObjFlyPathCtx)->idx + i].x;
                gXformVertsPtr[0].z = path[TASK_CTX(ObjFlyPathCtx)->idx + i + 1].z - path[TASK_CTX(ObjFlyPathCtx)->idx + i].z;
                a += (float)AngleAtan2Lerp(gXformVertsPtr[0].x, gXformVertsPtr[0].z) - (float)TASK_CTX(ObjFlyPathCtx)->obj->angle[1];
            }
            a *= 0.33333f;
        }
    }
    if (a > 2147483648.0f) {
        a -= 4294967296.0f;
    } else if (a < -2147483648.0f) {
        a += 4294967296.0f;
    }
    i = gFrameTicks * 59652325;
    if (a > 0.0f) {
        if ((TASK_CTX(ObjFlyPathCtx)->obj->angle[2] += i) > 0x1C71C728) {
            TASK_CTX(ObjFlyPathCtx)->obj->angle[2] = 0x1C71C728;
        }
    } else if (a < 0.0f) {
        if ((TASK_CTX(ObjFlyPathCtx)->obj->angle[2] -= i) < (s32)0xE38E38D8) {
            TASK_CTX(ObjFlyPathCtx)->obj->angle[2] = 0xE38E38D8;
        }
    } else if (TASK_CTX(ObjFlyPathCtx)->obj->angle[2] >= i) {
        TASK_CTX(ObjFlyPathCtx)->obj->angle[2] -= i;
    } else if (TASK_CTX(ObjFlyPathCtx)->obj->angle[2] <= -i) {
        TASK_CTX(ObjFlyPathCtx)->obj->angle[2] += i;
    } else {
        TASK_CTX(ObjFlyPathCtx)->obj->angle[2] = 0;
    }
    MtxEuler(TASK_CTX(ObjFlyPathCtx)->obj->angle, gScratchMtx->m);
    step = gFrameTicks * TASK_CTX(ObjFlyPathCtx)->speed;
    if (overshoot > 0.0f) {
        step += overshoot;
        TASK_CTX(ObjFlyPathCtx)->obj->pos.x = path[TASK_CTX(ObjFlyPathCtx)->idx].x + gScratchMtx->m[0][2] * step;
        TASK_CTX(ObjFlyPathCtx)->obj->pos.y = path[TASK_CTX(ObjFlyPathCtx)->idx].y + 320.0f + gScratchMtx->m[1][2] * step;
        TASK_CTX(ObjFlyPathCtx)->obj->pos.z = path[TASK_CTX(ObjFlyPathCtx)->idx].z + gScratchMtx->m[2][2] * step;
    } else {
        TASK_CTX(ObjFlyPathCtx)->obj->pos.x += gScratchMtx->m[0][2] * step;
        TASK_CTX(ObjFlyPathCtx)->obj->pos.y += gScratchMtx->m[1][2] * step;
        TASK_CTX(ObjFlyPathCtx)->obj->pos.z += gScratchMtx->m[2][2] * step;
    }
    gSectionObjCounts[TASK_CTX(ObjFlyPathCtx)->section]--;
    if (CollGroundHeight(TASK_CTX(ObjFlyPathCtx)->obj->pos.x, TASK_CTX(ObjFlyPathCtx)->obj->pos.z, &TASK_CTX(ObjFlyPathCtx)->section, (void *)gObjGroundNormalPtr, &TASK_CTX(ObjFlyPathCtx)->groundHit, &TASK_CTX(ObjFlyPathCtx)->groundKey) != 1.1754942e-38f) { /* gObjGroundNormalPtr holds the normal buffer address */
        TASK_CTX(ObjFlyPathCtx)->obj->slot = ObjFindTaggedInList(TASK_CTX(ObjFlyPathCtx)->groundHit, gCollHitCellIndex, TASK_CTX(ObjFlyPathCtx)->section, TASK_CTX(ObjFlyPathCtx)->obj->slot);
        TASK_CTX(ObjFlyPathCtx)->obj->progress = TASK_CTX(ObjFlyPathCtx)->groundHit->progress;
    }
    if (TASK_CTX(ObjFlyPathCtx)->soundStarted == 0 && CameraProgressDelta(TASK_CTX(ObjFlyPathCtx)->obj->progress) < 19200) {
        TASK_CTX(ObjFlyPathCtx)->soundStarted = 1;
        TaskCreate(ObjFlySoundTask, 0x2800);
    }
    TASK_CTX(ObjFlyPathCtx)->obj->tag &= 0xFF00FFFF;
    TASK_CTX(ObjFlyPathCtx)->obj->tag |= TASK_CTX(ObjFlyPathCtx)->section << 16;
    gSectionObjCounts[TASK_CTX(ObjFlyPathCtx)->section]++;
    TaskSetNext(TASK_CTX(ObjFlyPathCtx)->callback, 1);
}

#define CTX TASK_CTX(ObjFlyPathCtx)
#define OBJ TASK_CTX(ObjFlyPathCtx)->obj

/* Scheduler task for a climbing, banking object (the task's obj): moves
   it along its matrix's third column at the task's speed per tick over
   the ground, pitches it up (angle[0]) and turns/banks it (angle[1], angle[2])
   by fixed steps per tick, and starts task ObjFlySoundTask once
   CameraProgressDelta reports it within 19200. Frees the object while its cell
   (the task's section) is below the last-place racer's section. */
void ObjFlyPathExit(void)
{
    s32 i;

    if ((s32)CTX->section < gRacersByPlace[gNumRacers - 1]->section - 1) {
        OBJ->flags &= ~gObjFlagHasTask;
        OBJ->task = 0;
        ObjFree(OBJ);
        TaskSetNext(CTX->callback, -1);
        return;
    }
    MtxEuler(OBJ->angle, gScratchMtx->m);
    OBJ->pos.x += gScratchMtx->m[0][2] * (float)gFrameTicks * CTX->speed;
    OBJ->pos.y += gScratchMtx->m[1][2] * (float)gFrameTicks * CTX->speed;
    OBJ->pos.z += gScratchMtx->m[2][2] * (float)gFrameTicks * CTX->speed;
    gSectionObjCounts[CTX->section]--;
    if (CollGroundHeight(OBJ->pos.x, OBJ->pos.z, &CTX->section, (void *)gObjGroundNormalPtr, &CTX->groundHit, &CTX->groundKey) != 1.17549421e-38f) { /* gObjGroundNormalPtr holds the normal buffer address */
        OBJ->slot = ObjFindTaggedInList(CTX->groundHit, gCollHitCellIndex, CTX->section, OBJ->slot);
        OBJ->progress = CTX->groundHit->progress;
    }
    for (i = 0; i < gFrameTicks; i++) {
        if (OBJ->angle[0] > 0x1555555D) {
            OBJ->angle[0] = 0x1555555E;
        } else {
            OBJ->angle[0] += 0x5B05B0;
        }
        if (CTX->exitTurn <= 0x1555555D) {
            CTX->exitTurn += 0x5B05B0;
            OBJ->angle[1] += 0x5B05B0;
            if (!(OBJ->angle[2] > 0x1C71C727)) {
                OBJ->angle[2] += 0xB60B61;
            }
        } else if (OBJ->angle[2] > 0) {
            OBJ->angle[2] += -0xB60B61;
        } else {
            OBJ->angle[2] = 0;
        }
    }
    if (CTX->soundStarted == 0 && CameraProgressDelta(OBJ->progress) < 19200) {
        CTX->soundStarted = 1;
        TaskCreate(ObjFlySoundTask, 10240);
    }
    OBJ->tag &= 0xFF00FFFF;
    OBJ->tag |= CTX->section << 16;
    gSectionObjCounts[CTX->section]++;
    TaskSetNext(CTX->callback, 1);
}

/* Scheduler step: store SoundPlayInOwnSlot(0x57) in context word 6, then continue at ObjFlySoundWait. */
void ObjFlySoundTask(void)
{
    TASK_CTX(u32)[6] = SoundPlayInOwnSlot(0x57);
    TaskSetNext((u32)ObjFlySoundWait, 0);
}

/* Wait while sound slot `handle` still holds sound id 0x57 and an
   ObjFlyPathStartTask task still exists; then continue at ObjFlySoundStop. */
void ObjFlySoundWait(void)
{
    u32 handle = TASK_CTX(ObjFlySoundCtx)->handle;

    if (handle != 0) {
        if (gSoundSlotsPtr[handle].id != 0x57) {
            TaskSetNext(TASK_CTX(ObjFlySoundCtx)->callback, -1);
            return;
        }
    } else {
        TaskSetNext(TASK_CTX(ObjFlySoundCtx)->callback, -1);
        return;
    }
    if (TaskFind(ObjFlyPathStartTask) == 0) {
        TaskSetNext((u32)ObjFlySoundStop, 0);
        return;
    }
    TaskSetNext(TASK_CTX(ObjFlySoundCtx)->callback, 1);
}

/* Release the handle in context word 6 (if any), then return to the callback in word 1. */
void ObjFlySoundStop(void)
{
    u32 handle = TASK_CTX(u32)[6];

    if (handle != 0) {
        SoundStopSlot(handle);
    }
    TaskSetNext(TASK_CTX(u32)[1], -1);
}

/* Rising-object setup: section and item index from the object's tag, alpha 0xA0,
   the section's item list counted back from the end, and the home ground slot (a
   slot that is a pointer reads halfword 12 of its record); then ObjRiseReset. */
void ObjRiseLoopTask(void)
{
    TrackSectionData *sectionData;
    s32 slot;
    s32 count;

    TASK_CTX(ObjRiseCtx)->section = OBJ_SECTION(TASK_CTX(ObjRiseCtx)->obj);
    TASK_CTX(ObjRiseCtx)->idx = OBJ_TAG_INDEX(TASK_CTX(ObjRiseCtx)->obj);
    TASK_CTX(ObjRiseCtx)->obj->alpha = 0x600000A0;
    sectionData = gTrackSections[TASK_CTX(ObjRiseCtx)->section].data;
    count = sectionData->itemCount - TASK_CTX(ObjRiseCtx)->idx - 1;
    TASK_CTX(ObjRiseCtx)->points = sectionData->items;
    TASK_CTX(ObjRiseCtx)->idx = count;
    slot = TASK_CTX(ObjRiseCtx)->obj->slot;
    if (slot < 0) {
        /* A KSEG0 pointer (negative as s32) instead of an index. */
        slot = ((s16 *)slot)[12];
    }
    TASK_CTX(ObjRiseCtx)->homeSlot = slot;
    TaskSetNext((u32)ObjRiseReset, 0);
}

/* Put the object back at its point's height with no ground slot, pick a rise speed
   of 31.29 +- 50% and a 1-tick delay, then ObjRiseDelay. */
void ObjRiseReset(void)
{
    float speed;

    TASK_CTX(ObjRiseCtx)->obj->pos.y = TASK_CTX(ObjRiseCtx)->points[TASK_CTX(ObjRiseCtx)->idx].pos.y;
    TASK_CTX(ObjRiseCtx)->obj->slot = 0;
    speed = (RandSignedA() * 0.5f + 1.0f) * 31.288889f;
    TASK_CTX(ObjRiseCtx)->timer = 1;
    TASK_CTX(ObjRiseCtx)->speed = speed;
    TaskSetNext((u32)ObjRiseDelay, 0);
}

/* Count down the delay (task timer); when it runs out restore the home slot
   (homeSlot), set a 150-tick rise, look the slot up in the section and start ObjRiseStep. */
void ObjRiseDelay(void)
{
    s32 remaining = TASK_CTX(ObjRiseCtx)->timer - gFrameTicks;

    TASK_CTX(ObjRiseCtx)->timer = remaining;
    if (remaining <= 0) {
        s32 slot;

        TASK_CTX(ObjRiseCtx)->obj->slot = TASK_CTX(ObjRiseCtx)->homeSlot;
        TASK_CTX(ObjRiseCtx)->timer = 150;
        slot = TASK_CTX(ObjRiseCtx)->obj->slot;
        if (slot >= 0) {
            TASK_CTX(ObjRiseCtx)->obj->slot = ObjFindTagged(slot, TASK_CTX(ObjRiseCtx)->section);
        }
        TaskSetNext((u32)ObjRiseStep, 1);
        return;
    }
    TaskSetNext(TASK_CTX(ObjRiseCtx)->callback, 1);
}

/* Raise the object by speed per tick until the timer runs out (then ObjRiseReset),
   keeping its ground slot looked up in its section. */
void ObjRiseStep(void)
{
    s32 remaining = TASK_CTX(ObjRiseCtx)->timer - gFrameTicks;
    s32 slot;

    TASK_CTX(ObjRiseCtx)->timer = remaining;
    if (remaining <= 0) {
        TaskSetNext((u32)ObjRiseReset, 0);
        return;
    }
    TASK_CTX(ObjRiseCtx)->obj->pos.y += (float)gFrameTicks * TASK_CTX(ObjRiseCtx)->speed;
    slot = TASK_CTX(ObjRiseCtx)->obj->slot;
    if (slot >= 0) {
        TASK_CTX(ObjRiseCtx)->obj->slot = ObjFindTagged(slot, TASK_CTX(ObjRiseCtx)->section);
    }
    TaskSetNext(TASK_CTX(ObjRiseCtx)->callback, 1);
}

/* Start the path follower on the gSpinPathPoints path (count, then points):
 * reset the timers, store the object's section byte, play sound 0x9C and
 * continue with ObjSpinPathStep after two ticks. */
void ObjSpinPathTask(void)
{
    ObjPointPathCtx *context = TASK_CTX(ObjPointPathCtx);
    s32 *list = gSpinPathPoints;
    s32 count;
    SceneObject *object;

    context->timer = 0;
    context->idx = 0;
    count = list[0];
    context->points = (RacerVec3 *)&list[1];
    context->count = count;
    context->section = OBJ_SECTION(context->obj);
    context->groundKey = -1;
    context->groundHit = 0;
    object = context->obj;
    object->flags &= ~0x11;
    SoundPlayScaled(0x9C, 0xFF, 1.0f);
    TaskSetNext((u32)ObjSpinPathStep, 2);
}

/* Spin the object 3 degrees per tick while it follows its point list (period 2,
   rate 0.5), keeping its ground slot up to date; at the end of the list free it
   and end the task. */
void ObjSpinPathStep(void)
{
    s32 unused[2]; /* unused; reproduces the retail 8-byte frame slot */
    float ground;

    ground = gFrameTicks * 35791396.0f;
    TASK_CTX(ObjPointPathCtx)->obj->angle[1] += (s32)ground;
    if (ObjFollowPoints(2, 0.5f) != 0) {
        SceneObject *object = TASK_CTX(ObjPointPathCtx)->obj;

        object->flags &= ~gObjFlagHasTask;
        TASK_CTX(ObjPointPathCtx)->obj->task = 0;
        ObjFree(TASK_CTX(ObjPointPathCtx)->obj);
        TaskSetNext(TASK_CTX(ObjPointPathCtx)->callback, -1);
        return;
    }
    ground = CollGroundHeightSkip(TASK_CTX(ObjPointPathCtx)->obj->pos.x, TASK_CTX(ObjPointPathCtx)->obj->pos.z, &TASK_CTX(ObjPointPathCtx)->section, (void *)gObjGroundNormalPtr, /* gObjGroundNormalPtr holds the normal buffer address */
                           &TASK_CTX(ObjPointPathCtx)->groundHit, &TASK_CTX(ObjPointPathCtx)->groundKey);
    if (ground != 1.17549421e-38f) {
        s32 slot = ObjFindTaggedInList(TASK_CTX(ObjPointPathCtx)->groundHit, gCollHitCellIndex, TASK_CTX(ObjPointPathCtx)->section, TASK_CTX(ObjPointPathCtx)->obj->slot);
        register u32 mask = 0x80000000; /* kept in a register: retail tests with AND, not a sign branch */

        if (slot < 0 && (TASK_CTX(ObjPointPathCtx)->obj->slot & mask)) {
            ObjListMoveToLinked(TASK_CTX(ObjPointPathCtx)->obj);
        }
        TASK_CTX(ObjPointPathCtx)->obj->slot = slot;
    }
    TaskSetNext(TASK_CTX(ObjPointPathCtx)->callback, 1);
}

/* Same as ObjCellFlyTask plus a 40-tick timer. */
void ObjDelayedFlyTask(void)
{
    SceneObject *object;

    TASK_CTX(ObjDelayedFlyCtx)->dist = 0.0f;
    TASK_CTX(ObjDelayedFlyCtx)->section = OBJ_SECTION(TASK_CTX(ObjDelayedFlyCtx)->obj);
    TASK_CTX(ObjDelayedFlyCtx)->homeSlot = TASK_CTX(ObjDelayedFlyCtx)->obj->slot;
    TASK_CTX(ObjDelayedFlyCtx)->obj->slot = 0;
    object = TASK_CTX(ObjDelayedFlyCtx)->obj;
    TASK_CTX(ObjDelayedFlyCtx)->timer = 40;
    object->flags &= ~0x11;
    TaskSetNext((u32)ObjDelayedFlyWait, 0);
}

/* Count the task timer down by gFrameTicks; on expiry restore the object's slot
   from homeSlot, clear the sound handle and continue at ObjFlyStraightStep. */
void ObjDelayedFlyWait(void)
{
    if (gRaceStarted != 0) {
        ObjDelayedFlyCtx *context = TASK_CTX(ObjDelayedFlyCtx);
        s32 remaining = context->timer - gFrameTicks;

        context->timer = remaining;
        if (remaining <= 0) {
            context->obj->slot = context->homeSlot;
            context->sound = 0;
            TaskSetNext((u32)ObjFlyStraightStep, 0);
            return;
        }
    }
    TaskSetNext(TASK_CTX(ObjDelayedFlyCtx)->callback, 1);
}

/* Scheduler task moving its object 273.8 units per tick along the third
   column of the matrix MtxEuler builds from the object's angle (into
   gScratchMtx), starting sound 138 unless sound slot 0 already plays 138.
   When the distance so far (dist) reaches 38400 and the object is not
   flagged in gObjFlagActive, it clears the gObjFlagHasTask flag, detaches
   and frees the object and stops the task. */
void ObjFlyStraightStep(void)
{
    float step;

    if (TASK_CTX(ObjDelayedFlyCtx)->dist >= 38400.0f && !(TASK_CTX(ObjDelayedFlyCtx)->obj->flags & gObjFlagActive)) {
        TASK_CTX(ObjDelayedFlyCtx)->obj->flags &= ~gObjFlagHasTask;
        TASK_CTX(ObjDelayedFlyCtx)->obj->task = 0;
        ObjFree(TASK_CTX(ObjDelayedFlyCtx)->obj);
        TaskSetNext(TASK_CTX(ObjDelayedFlyCtx)->callback, -1);
        return;
    }
    if ((s32)TASK_CTX(ObjDelayedFlyCtx)->obj->slot >= 0) {
        TASK_CTX(ObjDelayedFlyCtx)->obj->slot = ObjFindTagged(TASK_CTX(ObjDelayedFlyCtx)->obj->slot, TASK_CTX(ObjDelayedFlyCtx)->section);
    }
    if (TASK_CTX(ObjDelayedFlyCtx)->sound == 0 && gSoundSlotsPtr[0].id != 138) {
        TASK_CTX(ObjDelayedFlyCtx)->sound = SoundPlayScaled(138, 192, 1.0f);
    }
    step = (float)gFrameTicks * 273.777771f;
    TASK_CTX(ObjDelayedFlyCtx)->dist += step;
    MtxEuler(TASK_CTX(ObjDelayedFlyCtx)->obj->angle, gScratchMtx->m);
    TASK_CTX(ObjDelayedFlyCtx)->obj->pos.x += gScratchMtx->m[0][2] * step;
    TASK_CTX(ObjDelayedFlyCtx)->obj->pos.y += gScratchMtx->m[1][2] * step;
    TASK_CTX(ObjDelayedFlyCtx)->obj->pos.z += gScratchMtx->m[2][2] * step;
    TaskSetNext(TASK_CTX(ObjDelayedFlyCtx)->callback, 1);
}

/* Snapshot the object's section and slot into the task, clear its slot and flags 0x11. */
void ObjCellFlyTask(void)
{
    SceneObject *object;

    TASK_CTX(ObjDelayedFlyCtx)->dist = 0.0f;
    TASK_CTX(ObjDelayedFlyCtx)->section = OBJ_SECTION(TASK_CTX(ObjDelayedFlyCtx)->obj);
    TASK_CTX(ObjDelayedFlyCtx)->homeSlot = TASK_CTX(ObjDelayedFlyCtx)->obj->slot;
    TASK_CTX(ObjDelayedFlyCtx)->obj->slot = 0;
    object = TASK_CTX(ObjDelayedFlyCtx)->obj;
    object->flags &= ~0x11;
    TaskSetNext((u32)ObjCellFlyWait, 0);
}

/* Wait until the race has started and a player is within two sectors of the
   object's sector (task section); then restore its ground slot (homeSlot), clear the
   sound handle and start ObjFlyClimbStep. */
void ObjCellFlyWait(void)
{
    if (gRaceStarted != 0 && RaceAnyPlayerAtSector(TASK_CTX(ObjDelayedFlyCtx)->section - 2) != 0) {
        TASK_CTX(ObjDelayedFlyCtx)->obj->slot = TASK_CTX(ObjDelayedFlyCtx)->homeSlot;
        TASK_CTX(ObjDelayedFlyCtx)->sound = 0;
        TaskSetNext((u32)ObjFlyClimbStep, 0);
        return;
    }
    TaskSetNext(TASK_CTX(ObjDelayedFlyCtx)->callback, 1);
}

/* Scheduler task flying its object along its matrix's third column at
   312.9 units per tick (distance in dist): from 9600 it starts banking
   (roll, angle[2], sound 141 once), from 19200 it pitches up (angle[0],
   capped at 60 degrees) and levels the bank; after
   38400 it is freed unless flagged in gObjFlagActive. */
void ObjFlyClimbStep(void)
{
    float f;

    if (TASK_CTX(ObjDelayedFlyCtx)->dist >= 38400.0f && !(TASK_CTX(ObjDelayedFlyCtx)->obj->flags & gObjFlagActive)) {
        TASK_CTX(ObjDelayedFlyCtx)->obj->flags &= ~gObjFlagHasTask;
        TASK_CTX(ObjDelayedFlyCtx)->obj->task = 0;
        ObjFree(TASK_CTX(ObjDelayedFlyCtx)->obj);
        TaskSetNext(TASK_CTX(ObjDelayedFlyCtx)->callback, -1);
        return;
    }
    if (TASK_CTX(ObjDelayedFlyCtx)->obj->slot >= 0) {
        TASK_CTX(ObjDelayedFlyCtx)->obj->slot = ObjFindTagged(TASK_CTX(ObjDelayedFlyCtx)->obj->slot, TASK_CTX(ObjDelayedFlyCtx)->section);
    }
    f = (float)gFrameTicks * 312.888885f;
    TASK_CTX(ObjDelayedFlyCtx)->dist += f;
    MtxEuler(TASK_CTX(ObjDelayedFlyCtx)->obj->angle, gScratchMtx->m);
    TASK_CTX(ObjDelayedFlyCtx)->obj->pos.x += gScratchMtx->m[0][2] * f;
    TASK_CTX(ObjDelayedFlyCtx)->obj->pos.y += gScratchMtx->m[1][2] * f;
    TASK_CTX(ObjDelayedFlyCtx)->obj->pos.z += gScratchMtx->m[2][2] * f;
    if (TASK_CTX(ObjDelayedFlyCtx)->dist >= 19200.0f) {
        f = (float)gFrameTicks * 11930465.0f;
        f = f + (float)TASK_CTX(ObjDelayedFlyCtx)->obj->angle[0];
        if (f > 715827904.0f) {
            f = 715827904.0f;
        }
        TASK_CTX(ObjDelayedFlyCtx)->obj->angle[0] = (s32)f;
        f = (float)gFrameTicks * 71582792.0f;
        f = f + (float)TASK_CTX(ObjDelayedFlyCtx)->obj->angle[2];
        if ((TASK_CTX(ObjDelayedFlyCtx)->obj->angle[2] < 0) & (f > 0.0f)) {
            f = 0.0f;
        }
        TASK_CTX(ObjDelayedFlyCtx)->obj->angle[2] = MathAngleFromFloat(&f);
    } else if (TASK_CTX(ObjDelayedFlyCtx)->dist >= 9600.0f) {
        f = (float)gFrameTicks * 71582792.0f;
        TASK_CTX(ObjDelayedFlyCtx)->obj->angle[2] += MathAngleFromFloat(&f);
        if (TASK_CTX(ObjDelayedFlyCtx)->sound == 0) {
            TASK_CTX(ObjDelayedFlyCtx)->sound = SoundPlayInOwnSlot(141);
        }
    }
    TaskSetNext(TASK_CTX(ObjDelayedFlyCtx)->callback, 1);
}

/* Words 2 and 4 of the context object hold an index or a KSEG0 pointer
   (negative as s32) whose s16 at +0x18 is the index; resolve and clear both. */
void ObjPathEndHideTask(void)
{
    register u32 mask = 0x80000000; /* kept in a register: retail tests with AND, not a sign branch */
    s32 unused[2]; /* unused; reproduces the retail 8-byte frame slot */
    s32 value;

    TASK_CTX(u32)[6] = ((u8 *)TASK_CTX(u32)[5])[0x19];
    value = ((s32 *)TASK_CTX(u32)[5])[2];
    TASK_CTX(u32)[7] = value;
    if (value < 0) {
        TASK_CTX(u32)[7] = ((s16 *)((s32 *)TASK_CTX(u32)[5])[2])[12];
    }
    ((s32 *)TASK_CTX(u32)[5])[2] = 0;
    value = ((s32 *)TASK_CTX(u32)[5])[4];
    TASK_CTX(u32)[8] = value;
    if (value & mask) {
        TASK_CTX(u32)[8] = ((s16 *)((s32 *)TASK_CTX(u32)[5])[4])[12];
    }
    ((s32 *)TASK_CTX(u32)[5])[4] = 0;
    TaskSetNext((u32)ObjPathEndAppearStep, 1);
}

/* Wait for the path leader to finish; then put the object at gPathLeaderEndPos with
   its saved slot and prevSlot, move it to the linked list when its slot is not a plain
   index (playing sound 147 unless it is already on), release its anim's hold bit,
   detach the object from this task and end it. */
void ObjPathEndAppearStep(void)
{
    if (gPathLeaderDone != 0) {
        register u32 mask = 0x80000000; /* kept in a register: retail tests with AND, not a sign branch */
        s32 unused[2]; /* unused; reproduces the retail 8-byte frame slot */
        AnimState *node;

        TASK_CTX(ObjEmitterCtx)->obj->pos = gPathLeaderEndPos;
        TASK_CTX(ObjEmitterCtx)->obj->slot = TASK_CTX(ObjEmitterCtx)->homeSlot;
        TASK_CTX(ObjEmitterCtx)->obj->prevSlot = TASK_CTX(ObjEmitterCtx)->homePrevSlot;
        if (TASK_CTX(ObjEmitterCtx)->obj->slot < 0
            || (TASK_CTX(ObjEmitterCtx)->obj->slot = ObjFindTagged(TASK_CTX(ObjEmitterCtx)->obj->slot, TASK_CTX(ObjEmitterCtx)->section),
                TASK_CTX(ObjEmitterCtx)->obj->slot & mask)) {
            ObjListMoveToLinked(TASK_CTX(ObjEmitterCtx)->obj);
            if (SoundFindSlot(147) == -1) {
                SoundPlayScaled(147, 255, 1.0f);
            }
        }
        node = AnimFind(TASK_CTX(ObjEmitterCtx)->obj);
        if (node != 0) {
            node->timer &= 0x7FFFFFFF;
        }
        if (TASK_CTX(ObjEmitterCtx)->obj->task == (SceneTask *)TASK_CTX(ObjEmitterCtx)) {
            SceneTask *task = TASK_CTX(ObjEmitterCtx)->obj->task;

            TASK_CTX(ObjEmitterCtx)->obj->task = 0;
            task->obj->flags &= ~gObjFlagHasTask;
        }
        TaskSetNext(TASK_CTX(ObjEmitterCtx)->callback, -1);
        return;
    }
    TaskSetNext(TASK_CTX(ObjEmitterCtx)->callback, 1);
}

/* Words 2 and 4 of the context object hold an index or a KSEG0 pointer
   (negative as s32) whose s16 at +0x18 is the index; resolve and clear both. */
void ObjPathEndEmitterTask(void)
{
    register u32 mask = 0x80000000; /* kept in a register: retail tests with AND, not a sign branch */
    s32 unused[2]; /* unused; reproduces the retail 8-byte frame slot */
    s32 value;

    TASK_CTX(u32)[6] = ((u8 *)TASK_CTX(u32)[5])[0x19];
    value = ((s32 *)TASK_CTX(u32)[5])[2];
    TASK_CTX(u32)[7] = value;
    if (value < 0) {
        TASK_CTX(u32)[7] = ((s16 *)((s32 *)TASK_CTX(u32)[5])[2])[12];
    }
    ((s32 *)TASK_CTX(u32)[5])[2] = 0;
    value = ((s32 *)TASK_CTX(u32)[5])[4];
    TASK_CTX(u32)[8] = value;
    if (value & mask) {
        TASK_CTX(u32)[8] = ((s16 *)((s32 *)TASK_CTX(u32)[5])[4])[12];
    }
    ((s32 *)TASK_CTX(u32)[5])[4] = 0;
    TaskSetNext((u32)ObjPathEndEmitterWait, 0);
}

/* Wait for the path leader to finish; then put the object at gPathLeaderEndPos with
   its saved slot and prevSlot, move it to the linked list when its slot is not a plain
   index, keep its yaw as the launch angle, set task flag 1 and start ObjEmitLaunchedPiece. */
void ObjPathEndEmitterWait(void)
{
    if (gPathLeaderDone != 0) {
        register u32 mask = 0x80000000; /* kept in a register: retail tests with AND, not a sign branch */
        s32 unused[2]; /* unused; reproduces the retail 8-byte frame slot */

        TASK_CTX(ObjEmitterCtx)->obj->pos = gPathLeaderEndPos;
        TASK_CTX(ObjEmitterCtx)->obj->slot = TASK_CTX(ObjEmitterCtx)->homeSlot;
        TASK_CTX(ObjEmitterCtx)->obj->prevSlot = TASK_CTX(ObjEmitterCtx)->homePrevSlot;
        if (TASK_CTX(ObjEmitterCtx)->obj->slot < 0
            || (TASK_CTX(ObjEmitterCtx)->obj->slot = ObjFindTagged(TASK_CTX(ObjEmitterCtx)->obj->slot, TASK_CTX(ObjEmitterCtx)->section),
                TASK_CTX(ObjEmitterCtx)->obj->slot & mask)) {
            ObjListMoveToLinked(TASK_CTX(ObjEmitterCtx)->obj);
        }
        TASK_CTX(ObjEmitterCtx)->angle = TASK_CTX(ObjEmitterCtx)->obj->angle[1];
        TASK_CTX(ObjEmitterCtx)->classMask |= 1;
        TaskSetNext((u32)ObjEmitLaunchedPiece, 1);
        return;
    }
    TaskSetNext(TASK_CTX(ObjEmitterCtx)->callback, 1);
}

/* Spawn a piece (model gLaunchedPieceTemplate) and give its task a random launch
   velocity (task vel) along the context angle, then move it one
   step. */
void ObjEmitLaunchedPiece(void)
{
    SceneObject *object = ObjSpawnDropAtCurrent(gLaunchedPieceTemplate, TASK_CTX(ObjEmitterCtx)->section);
    SceneTask *task;

    if (object != 0 && (task = object->task) != 0) {
        float f = RandSignedA() /* launch speed, later reused for elapsed time */ * 23.466667f + 31.288889f;
        float yawSin = AngleSinCosLerp(TASK_CTX(ObjEmitterCtx)->angle, &task->vel[0]);

        task->vel[1] = yawSin;
        task->vel[2] = task->vel[0] * -11.733334f - f * yawSin;
        task->vel[0] = task->vel[1] * -11.733334f + f * task->vel[0];
        task->vel[1] = RandSignedA() * 26.400002f + 52.800003f;
        f = (float)gFrameTicks;
        object->pos.x += f * task->vel[0];
        object->pos.y += f * task->vel[1] + object->model->max.y * 0.67f;
        object->pos.z += f * task->vel[2];
    }
    TaskSetNext(TASK_CTX(ObjEmitterCtx)->callback, 1);
}

/* Wait for the path leader to finish; then set up the topple (section from the
   tag, speed 0, start pitch, no sound) and start ObjToppleDelay with 58 ticks. */
void ObjToppleTask(void)
{
    if (gPathLeaderDone != 0) {
        SceneObject *object = TASK_CTX(ObjToppleCtx)->obj;

        object->flags &= ~0x11;
        TASK_CTX(ObjToppleCtx)->section = OBJ_SECTION(TASK_CTX(ObjToppleCtx)->obj);
        TASK_CTX(ObjToppleCtx)->speed = 0;
        TASK_CTX(ObjToppleCtx)->angle = (s32)TASK_CTX(ObjToppleCtx)->obj->angle[0];
        TASK_CTX(ObjToppleCtx)->sound = 0;
        TASK_CTX(ObjToppleCtx)->timer = 58;
        TaskSetNext((u32)ObjToppleDelay, 1);
        return;
    }
    TaskSetNext(TASK_CTX(ObjToppleCtx)->callback, 1);
}

/* Count down the topple delay (task word 8); when it runs out start ObjToppleStep
   with the timer at 1. */
void ObjToppleDelay(void)
{
    s32 remaining = TASK_CTX(u32)[8] - gFrameTicks;

    TASK_CTX(u32)[8] = remaining;
    if (remaining <= 0) {
        TASK_CTX(u32)[8] = 1;
        TaskSetNext((u32)ObjToppleStep, 1);
        return;
    }
    TaskSetNext(TASK_CTX(u32)[1], 1);
}

/* Falling/bouncing object task: integrates the context's fall speed into a
   binary-angle tilt (angle[0]). On each impact (angle below -60 degrees) it
   computes the impact point from the object's matrix, spawns the debris
   objects listed in gToppleDebris ({model, heading} pairs, 0-terminated)
   with ObjDebrisTask motion tasks, kicks the already-spawned pieces in
   gToppleDebris2, and bounces back with -0.15x speed until the bounce count
   runs out, then hands over to ObjFreeWhenAllPassed. */
void ObjToppleStep(void)
{
    s32 i;
    s32 *debrisList;
    s32 model;
    s32 angle;
    SceneObject *piece;
    SceneTask *pieceTask;
    float *mtx;

    for (i = 0; i < gFrameTicks; i++) {
        if ((TASK_CTX(ObjToppleCtx)->speed -= 596523.25f) < -71582792.0f) TASK_CTX(ObjToppleCtx)->speed = -71582792.0f;
        if ((TASK_CTX(ObjToppleCtx)->angle += TASK_CTX(ObjToppleCtx)->speed) < -715827904.0f) {
            TASK_CTX(ObjToppleCtx)->angle = -715827904.0f;
            TASK_CTX(ObjToppleCtx)->obj->angle[0] = 0xD5555540;
            MtxEuler(TASK_CTX(ObjToppleCtx)->obj->angle, gScratchMtx->m);
            mtx = gScratchMtx->m[0];
            gXformVertsPtr->x = mtx[0] * 0.0f + mtx[1] * 3840.0f + mtx[2] * 1280.0f + TASK_CTX(ObjToppleCtx)->obj->pos.x;
            gXformVertsPtr->y = mtx[4] * 0.0f + mtx[5] * 3840.0f + mtx[6] * 1280.0f + TASK_CTX(ObjToppleCtx)->obj->pos.y;
            gXformVertsPtr->z = mtx[8] * 0.0f + mtx[9] * 3840.0f + mtx[10] * 1280.0f + TASK_CTX(ObjToppleCtx)->obj->pos.z;
            debrisList = gToppleDebris;
            while ((model = *debrisList++) != 0) {
                angle = TASK_CTX(ObjToppleCtx)->obj->angle[1] - 0x80000000 + *debrisList++;
                piece = ObjAlloc((u32 *)model); /* model holds the template address */
                if (piece == 0) {
                    continue;
                }
                piece->pos = *gXformVertsPtr;
                piece->angle[0] = 0;
                piece->angle[1] = 0;
                piece->angle[2] = 0;
                piece->slot = TASK_CTX(ObjToppleCtx)->obj->slot;
                piece->progress = TASK_CTX(ObjToppleCtx)->obj->progress;
                piece->tag = TASK_CTX(ObjToppleCtx)->obj->tag;
                piece->kind = 7;
                piece->paletteTable = gObjSheetPaletteTables[1];
                piece->paletteBase = gObjSheetPaletteBases[1];
                piece->imageBase = gObjSheetImageBases[1];
                piece->flags |= 0x10801000;
                ObjAdd(piece);
                gSectionObjCounts[TASK_CTX(ObjToppleCtx)->section]++;
                pieceTask = TaskCreateRaw(ObjDebrisTask, 0x2800);
                if (pieceTask == 0) {
                    continue;
                }
                piece->flags |= gObjFlagHasTask;
                piece->task = pieceTask;
                pieceTask->obj = piece;
                pieceTask->vel[0] = AngleSinCos(angle, &pieceTask->vel[2]) * 39.111111f;
                pieceTask->vel[2] *= 39.111111f;
                pieceTask->vel[1] = -31.288889f;
                pieceTask->spin[0] = RandSigned() * 59652324.0f;
                pieceTask->spin[1] = RandSigned() * 59652324.0f;
                pieceTask->spin[2] = RandSigned() * 59652324.0f;
                pieceTask->sound = 417;
                pieceTask->volume = 255;
                piece->pos.x += gFrameTicks * pieceTask->vel[0];
                piece->pos.y += gFrameTicks * pieceTask->vel[1];
                piece->pos.z += gFrameTicks * pieceTask->vel[2];
            }
            debrisList = gToppleDebris2;
            while ((model = *debrisList++) != 0) {
                angle = TASK_CTX(ObjToppleCtx)->obj->angle[1] - 0x80000000 + *debrisList++;
                piece = ObjSpawnDropAtCurrent((void *)model, TASK_CTX(ObjToppleCtx)->section); /* gToppleDebris holds template addresses as words */
                if (piece == 0) {
                    continue;
                }
                piece->pos = *gXformVertsPtr;
                piece->paletteBase += 32;
                pieceTask = piece->task;
                if (pieceTask == 0) {
                    continue;
                }
                pieceTask->vel[0] = AngleSinCos(angle, &pieceTask->vel[2]) * 62.577778f;
                pieceTask->vel[2] *= 62.577778f;
                piece->pos.x += gFrameTicks * pieceTask->vel[0];
                piece->pos.z += gFrameTicks * pieceTask->vel[2];
            }
            if (--TASK_CTX(ObjToppleCtx)->timer > 0) {
                TASK_CTX(ObjToppleCtx)->speed *= -0.15f;
            } else {
                TaskSetNext((u32)ObjFreeWhenAllPassed, 0);
                return;
            }
        } else {
            TASK_CTX(ObjToppleCtx)->obj->angle[0] = TASK_CTX(ObjToppleCtx)->angle;
        }
    }
    if (TASK_CTX(ObjToppleCtx)->sound == 0 && TASK_CTX(ObjToppleCtx)->angle < -477218592.0f && (TASK_CTX(ObjToppleCtx)->obj->flags & gObjFlagActive)) {
        TASK_CTX(ObjToppleCtx)->sound = SoundPlayScaled(228, 255, 1.0f);
    }
    TaskSetNext(TASK_CTX(ObjToppleCtx)->callback, 1);
}

/* Free the object (and end the task) once the last-placed racer is more than one
   section past the object's section (the task's section); until then wait a frame. */
void ObjFreeWhenAllPassed(void)
{
    if ((s32)TASK_CTX(ObjToppleCtx)->section < gRacersByPlace[gNumRacers - 1]->section - 1) {
        SceneObject *object = TASK_CTX(ObjToppleCtx)->obj;

        object->flags &= ~gObjFlagHasTask;
        TASK_CTX(ObjToppleCtx)->obj->task = 0;
        ObjFree(TASK_CTX(ObjToppleCtx)->obj);
        TaskSetNext(TASK_CTX(ObjToppleCtx)->callback, -1);
        return;
    }
    TaskSetNext(TASK_CTX(ObjToppleCtx)->callback, 1);
}

/* Path follower start: once RaceAnyPlayerPast accepts the object, point the
 * context at the gSpawnerPath path (count, then nodes), reset the timers,
 * store the object's section (tag byte 1) and continue with ObjPathSpawnerStep. */
void ObjPathSpawnerTask(void)
{
    if (RaceAnyPlayerPast(TASK_CTX(ObjPathSpawnerCtx)->path.obj->progress - 0xE100) != 0) {
        ObjPathSpawnerCtx *context = TASK_CTX(ObjPathSpawnerCtx);
        s32 *list = gSpawnerPath;
        s32 count;
        SceneObject *object;

        context->path.timer = 0;
        context->path.idx = 0;
        count = list[0];
        context->path.path = (TrackObjKey *)&list[1];
        context->path.count = count;
        context->path.section = OBJ_SECTION(context->path.obj);
        context->path.groundKey = -1;
        context->path.sound = 1;
        context->soundTimes = gPathSpawnerSoundTimes;
        context->path.groundHit = 0;
        context->shedding = 0;
        context->dropTimes = gPathSpawnerDropTimes;
        object = context->path.obj;
        object->flags &= ~0x11;
        TaskSetNext((u32)ObjPathSpawnerStep, 0);
        return;
    }
    TaskSetNext(TASK_CTX(ObjPathSpawnerCtx)->path.callback, 1);
}

/* Matched 2026-12-03 (pass 48; parked draft history: git d3629fb,
 * src/nonmatching/parked/ObjPathSpawnerStep.c). Evidence-backed form, per the
 * user's ruling: the launch step (scale v[6], set v[8], step the position by
 * f) is a do { } while (0) macro, OBJ_LAUNCH. Retail's registers require it:
 * flow.c counts references inside a loop note twice, so object reaches
 * 15 refs over 36 insns (global.c priority 1.25) against v's 12 over 30
 * (1.20) and takes s0, as retail does; without the wrapper v wins 0.80 to
 * 0.75 and the two pointers swap s0/s1 (16 words). Only this region works
 * (1 of 56 statement runs), and the wrapper fixes no other parked draft.
 * Earlier notes on the rest of the function (one-line statements for the
 * -g hazard nops, the shared `f = FRAME_TICKS_ELEM` line) still apply. */

/* OBJ_LAUNCH's gFrameTicks read: retail keeps the load after the velocity
 * store, which GCC 2.7 does only for an in-struct (or array element) read,
 * so it reads the scalar through a one-member record view. */
#define FRAME_TICKS_ELEM (((struct { s32 ticks; } *)&gFrameTicks)->ticks)
#undef CTX
#define CTX TASK_CTX(ObjPathSpawnerCtx)
#undef OBJ
#define OBJ TASK_CTX(ObjPathSpawnerCtx)->path.obj

/* Scheduler task for an object that sheds pieces: two timetables
   (dropTimes and soundTimes, compared with the key index) toggle shedding
   and allow restarting its sound; it follows the ground, plays
   sound 84 louder when nearer (within 25600), and while shedding spawns
   gLaunchedPieceTemplate pieces thrown back along its heading. Stops when
   ObjFollowKeyframes says so. */
/* Scale the x velocity, set z, and step the position by f. */
#define OBJ_LAUNCH(pos, vel, s, up, f, c) do { \
    c = (vel)[0] * -11.7333336f; \
    (vel)[0] = c; \
    f = FRAME_TICKS_ELEM; (vel)[2] = (s) * 11.7333336f; (pos).x += f * c; \
    (pos).y += f * (up); \
    (pos).z += f * (vel)[2]; \
} while (0)

void ObjPathSpawnerStep(void)
{
    float dist;

    if (ObjFollowKeyframes(2, 0.5f, 0)) {
        OBJ->flags &= ~gObjFlagHasTask;
        OBJ->task = 0;
        TaskSetNext(CTX->path.callback, -1);
        return;
    }
    if (*CTX->dropTimes < CTX->path.idx) {
        CTX->dropTimes++;
        CTX->shedding ^= 1;
    }
    if (*CTX->soundTimes < CTX->path.idx) {
        CTX->soundTimes++;
        CTX->path.sound = CTX->path.sound == 0;
    }
    gSectionObjCounts[CTX->path.section]--;
    if (CollGroundHeightSkip(OBJ->pos.x, OBJ->pos.z, &CTX->path.section, (void *)gObjGroundNormalPtr, &CTX->path.groundHit, &CTX->path.groundKey) != 1.17549421e-38f) { /* gObjGroundNormalPtr holds the normal buffer address */
        OBJ->slot = ObjFindTaggedInList(CTX->path.groundHit, gCollHitCellIndex, CTX->path.section, OBJ->slot);
        OBJ->progress = CTX->path.groundHit->progress;
    }
    OBJ->tag &= 0xFF00FFFF;
    OBJ->tag |= CTX->path.section << 16;
    gSectionObjCounts[CTX->path.section]++;
    dist = CameraProgressDelta(OBJ->progress);
    if (CTX->path.sound == 0) {
        dist = (dist < 0.0f) ? -dist : dist;
        if (dist < 25600.0f) {
            dist = dist * 0.00625f + 95.0f;
            CTX->path.sound = SoundPlayScaled(84, (s32)dist, 1.0f);
            CTX->soundTimes++;
        }
    }
    if (CTX->shedding != 0) {
        SceneObject *object = ObjSpawnDropAtCurrent(gLaunchedPieceTemplate, CTX->path.section);
        SceneTask *v;

        if (object != 0 && (v = object->task) != 0) {
            float up = -35.2000008f;
            float yawSin;
            float f;
            float c;

            v->vel[1] = up;
            yawSin = AngleSinCosLerp(OBJ->angle[1], &v->vel[0]);
            OBJ_LAUNCH(object->pos, v->vel, yawSin, up, f, c);
        }
    }
    TaskSetNext(CTX->path.callback, 1);
}

/* Start walking the list at gFollowerPathA: word 0 is the count, entries follow. */
void ObjPathFollowerATask(void)
{
    s32 *list = gFollowerPathA;
    s32 count = *list++;

    TASK_CTX(ObjKeyPathCtx)->path = (TrackObjKey *)list;
    TASK_CTX(ObjKeyPathCtx)->count = count;
    TASK_CTX(ObjKeyPathCtx)->section = OBJ_SECTION(TASK_CTX(ObjKeyPathCtx)->obj);
    TASK_CTX(ObjKeyPathCtx)->groundHit = 0;
    TASK_CTX(ObjKeyPathCtx)->obj->slot = 0;
    TASK_CTX(ObjKeyPathCtx)->sound = 0;
    TaskSetNext((u32)ObjPathFollowerWaitLead, 1);
}

/* Start walking the list at gFollowerPathB: word 0 is the count, entries follow. */
void ObjPathFollowerBTask(void)
{
    s32 *list = gFollowerPathB;
    s32 count = *list++;

    TASK_CTX(ObjKeyPathCtx)->path = (TrackObjKey *)list;
    TASK_CTX(ObjKeyPathCtx)->count = count;
    TASK_CTX(ObjKeyPathCtx)->section = OBJ_SECTION(TASK_CTX(ObjKeyPathCtx)->obj);
    TASK_CTX(ObjKeyPathCtx)->groundHit = 0;
    TASK_CTX(ObjKeyPathCtx)->obj->slot = 0;
    TASK_CTX(ObjKeyPathCtx)->sound = 1;
    TaskSetNext((u32)ObjPathFollowerWaitLead, 1);
}

/* Wait for the path leader to start; then reset the follower (timer, point index,
   ground key), clear object flags 0x11 and start ObjPathFollowerStep in 10 ticks. */
void ObjPathFollowerWaitLead(void)
{
    if (gPathLeaderStarted != 0) {
        SceneObject *object;

        TASK_CTX(ObjKeyPathCtx)->timer = 0;
        TASK_CTX(ObjKeyPathCtx)->idx = 0;
        TASK_CTX(ObjKeyPathCtx)->groundKey = -1;
        object = TASK_CTX(ObjKeyPathCtx)->obj;
        object->flags &= ~0x11;
        TaskSetNext((u32)ObjPathFollowerStep, 10);
        return;
    }
    TaskSetNext(TASK_CTX(ObjKeyPathCtx)->callback, 1);
}

/* Ground-following object task (sibling of ObjPathLeaderStep): ends when
 * ObjFollowKeyframes reports the object expired, otherwise snaps the object to
 * the surface, starts sound 141 once it is within 12800 units, and stores
 * the surface cell in bits 16-23 of tag. One register variable holds
 * both the expiry result and the 0x80000000 mask, as in retail. */
void ObjPathFollowerStep(void)
{
    float t;
    s32 type;
    register u32 bits;
    s32 unused[2]; /* unused; reproduces the retail 8-byte frame slot */

    bits = ObjFollowKeyframes(2, 0.5f, 5);
    if (bits != 0) {
        TASK_CTX(ObjKeyPathCtx)->obj->flags &= ~gObjFlagHasTask;
        TASK_CTX(ObjKeyPathCtx)->obj->task = 0;
        ObjFree(TASK_CTX(ObjKeyPathCtx)->obj);
        TaskSetNext(TASK_CTX(ObjKeyPathCtx)->callback, -1);
        return;
    }
    if (CollGroundHeightSkip(TASK_CTX(ObjKeyPathCtx)->obj->pos.x, TASK_CTX(ObjKeyPathCtx)->obj->pos.z, &TASK_CTX(ObjKeyPathCtx)->section, (void *)gObjGroundNormalPtr, &TASK_CTX(ObjKeyPathCtx)->groundHit, &TASK_CTX(ObjKeyPathCtx)->groundKey) != 1.1754942e-38f) { /* gObjGroundNormalPtr holds the normal buffer address */
        type = ObjFindTaggedInList(TASK_CTX(ObjKeyPathCtx)->groundHit, gCollHitCellIndex, TASK_CTX(ObjKeyPathCtx)->section, TASK_CTX(ObjKeyPathCtx)->obj->prevSlot);
        bits = 0x80000000;
        if (type < 0 && !(TASK_CTX(ObjKeyPathCtx)->obj->prevSlot & bits)) {
            ObjListMoveToLinked(TASK_CTX(ObjKeyPathCtx)->obj);
        }
        if (TASK_CTX(ObjKeyPathCtx)->obj->prevSlot & bits) {
            if (TASK_CTX(ObjKeyPathCtx)->obj->prevSlot != type) {
                TASK_CTX(ObjKeyPathCtx)->obj->slot = TASK_CTX(ObjKeyPathCtx)->obj->prevSlot;
            }
        }
        TASK_CTX(ObjKeyPathCtx)->obj->prevSlot = type;
        TASK_CTX(ObjKeyPathCtx)->obj->progress = TASK_CTX(ObjKeyPathCtx)->groundHit->progress;
    }
    t = CameraProgressDelta(TASK_CTX(ObjKeyPathCtx)->obj->progress);
    if (t > 0.0f) {
        t *= 0.5f;
    }
    if (TASK_CTX(ObjKeyPathCtx)->sound == 0) {
        if (t < 0.0f ? -t < 12800.0f : t < 12800.0f) {
            TASK_CTX(ObjKeyPathCtx)->sound = SoundPlayInOwnSlot(141);
        }
    }
    TASK_CTX(ObjKeyPathCtx)->obj->tag &= 0xFF00FFFF;
    TASK_CTX(ObjKeyPathCtx)->obj->tag |= TASK_CTX(ObjKeyPathCtx)->section << 16;
    TaskSetNext(TASK_CTX(ObjKeyPathCtx)->callback, 1);
}

/* One-shot task: clear the path leader started/done flags and end. */
void TrackResetPathFlagsTask(void)
{
    u32 *context = TASK_CTX(u32);

    gPathLeaderStarted = 0;
    gPathLeaderDone = 0;
    TaskSetNext(context[1], -1);
}

/* Start walking the list at gLeaderPath: word 0 is the count, entries follow. */
void ObjPathLeaderTask(void)
{
    s32 *list = gLeaderPath;
    s32 count = *list++;

    TASK_CTX(ObjKeyPathCtx)->path = (TrackObjKey *)list;
    TASK_CTX(ObjKeyPathCtx)->count = count;
    TASK_CTX(ObjKeyPathCtx)->section = OBJ_SECTION(TASK_CTX(ObjKeyPathCtx)->obj);
    TASK_CTX(ObjKeyPathCtx)->groundHit = 0;
    TASK_CTX(ObjKeyPathCtx)->obj->slot = 0;
    TASK_CTX(ObjKeyPathCtx)->sound = 0;
    TaskSetNext((u32)ObjPathLeaderWaitRacer, 1);
}

/* Wait until a player reaches the sector after the leader's; then reset it (timer,
   point index, ground key), raise gPathLeaderStarted, clear object flags 0x11 and
   start ObjPathLeaderStep in 10 ticks. */
void ObjPathLeaderWaitRacer(void)
{
    if (RaceAnyPlayerAtSector(TASK_CTX(ObjKeyPathCtx)->section + 1) != 0) {
        SceneObject *object;

        TASK_CTX(ObjKeyPathCtx)->timer = 0;
        TASK_CTX(ObjKeyPathCtx)->idx = 0;
        TASK_CTX(ObjKeyPathCtx)->groundKey = -1;
        gPathLeaderStarted = 1;
        object = TASK_CTX(ObjKeyPathCtx)->obj;
        object->flags &= ~0x11;
        TaskSetNext((u32)ObjPathLeaderStep, 10);
        return;
    }
    TaskSetNext(TASK_CTX(ObjKeyPathCtx)->callback, 1);
}

/* Path-follower object task: advances along a 24-byte node path at half a
   node per tick, interpolating the object's position and wrapped rotation
   (degrees -> binary angle) between nodes, snaps it to the ground/surface
   (CollGroundHeightSkip/ObjFindTaggedInList), plays a sound while near, and spawns a
   marker object (ObjSpawnDropAtCurrent) every 32 nodes. At the last node it stores
   the final position in gPathLeaderEndPos, frees the object and ends the task. */
void ObjPathLeaderStep(void)
{
    s32 step = 0;
    TrackObjKey *n;
    float t;
    s32 type;
    SceneObject *puff;
    register u32 mask;
    s32 unused[2]; /* unused; reproduces the retail 8-byte frame slot */

    TASK_CTX(ObjKeyPathCtx)->timer += gFrameTicks;
    while (TASK_CTX(ObjKeyPathCtx)->timer >= 2) {
        TASK_CTX(ObjKeyPathCtx)->timer -= 2;
        TASK_CTX(ObjKeyPathCtx)->idx++;
        if (step == 0 && TASK_CTX(ObjKeyPathCtx)->idx >= 97) {
            step = -1;
        } else if (!(TASK_CTX(ObjKeyPathCtx)->idx & 0x1F)) {
            step = 1;
        }
    }
    n = TASK_CTX(ObjKeyPathCtx)->path;
    if (TASK_CTX(ObjKeyPathCtx)->idx >= TASK_CTX(ObjKeyPathCtx)->count - 1) {
        n += TASK_CTX(ObjKeyPathCtx)->count - 1;
        gPathLeaderEndPos.x = n->pos.x;
        gPathLeaderEndPos.y = n->pos.y;
        gPathLeaderEndPos.z = n->pos.z;
        TASK_CTX(ObjKeyPathCtx)->obj->flags &= ~gObjFlagHasTask;
        TASK_CTX(ObjKeyPathCtx)->obj->task = 0;
        gPathLeaderDone = 1;
        ObjFree(TASK_CTX(ObjKeyPathCtx)->obj);
        TaskSetNext(TASK_CTX(ObjKeyPathCtx)->callback, -1);
        return;
    }
    n += TASK_CTX(ObjKeyPathCtx)->idx;
    gXformVertsPtr->x = n[1].pos.x - n->pos.x;
    gXformVertsPtr->y = n[1].pos.y - n->pos.y;
    gXformVertsPtr->z = n[1].pos.z - n->pos.z;
    t = TASK_CTX(ObjKeyPathCtx)->timer * 0.5f;
    TASK_CTX(ObjKeyPathCtx)->obj->pos.x = n->pos.x + t * gXformVertsPtr->x;
    TASK_CTX(ObjKeyPathCtx)->obj->pos.y = n->pos.y + t * gXformVertsPtr->y;
    TASK_CTX(ObjKeyPathCtx)->obj->pos.z = n->pos.z + t * gXformVertsPtr->z;
    gXformVertsPtr->x = n[1].rot.x - n->rot.x;
    gXformVertsPtr->z = n[1].rot.z - n->rot.z;
    while (gXformVertsPtr->x > 180.0f) {
        gXformVertsPtr->x -= 360.0f;
    }
    while (gXformVertsPtr->x < -180.0f) {
        gXformVertsPtr->x += 360.0f;
    }
    while (gXformVertsPtr->z > 180.0f) {
        gXformVertsPtr->z -= 360.0f;
    }
    while (gXformVertsPtr->z < -180.0f) {
        gXformVertsPtr->z += 360.0f;
    }
    gXformVertsPtr->x = n->rot.x + t * gXformVertsPtr->x;
    gXformVertsPtr->z = n->rot.z + t * gXformVertsPtr->z;
    TASK_CTX(ObjKeyPathCtx)->obj->angle[0] = gXformVertsPtr->x * 11930465.0f;
    TASK_CTX(ObjKeyPathCtx)->obj->angle[2] = gXformVertsPtr->z * 11930465.0f;
    t = gFrameTicks * 71582792.0f;
    TASK_CTX(ObjKeyPathCtx)->obj->angle[1] += (s32)t;
    if (CollGroundHeightSkip(TASK_CTX(ObjKeyPathCtx)->obj->pos.x, TASK_CTX(ObjKeyPathCtx)->obj->pos.z, &TASK_CTX(ObjKeyPathCtx)->section, (void *)gObjGroundNormalPtr, &TASK_CTX(ObjKeyPathCtx)->groundHit, &TASK_CTX(ObjKeyPathCtx)->groundKey) != 1.1754942e-38f) { /* gObjGroundNormalPtr holds the normal buffer address */
        type = ObjFindTaggedInList(TASK_CTX(ObjKeyPathCtx)->groundHit, gCollHitCellIndex, TASK_CTX(ObjKeyPathCtx)->section, TASK_CTX(ObjKeyPathCtx)->obj->prevSlot);
        mask = 0x80000000;
        if (type < 0 && !(TASK_CTX(ObjKeyPathCtx)->obj->prevSlot & mask)) {
            ObjListMoveToLinked(TASK_CTX(ObjKeyPathCtx)->obj);
        }
        if (TASK_CTX(ObjKeyPathCtx)->obj->prevSlot & mask) {
            if (TASK_CTX(ObjKeyPathCtx)->obj->prevSlot != type) {
                TASK_CTX(ObjKeyPathCtx)->obj->slot = TASK_CTX(ObjKeyPathCtx)->obj->prevSlot;
            }
        }
        TASK_CTX(ObjKeyPathCtx)->obj->prevSlot = type;
        TASK_CTX(ObjKeyPathCtx)->obj->progress = TASK_CTX(ObjKeyPathCtx)->groundHit->progress;
    }
    t = CameraProgressDelta(TASK_CTX(ObjKeyPathCtx)->obj->progress);
    if (t > 0.0f) {
        t *= 0.5f;
    }
    if (TASK_CTX(ObjKeyPathCtx)->sound == 0) {
        if (t < 0.0f ? -t < 25600.0f : t < 25600.0f) {
            TASK_CTX(ObjKeyPathCtx)->sound = SoundPlayScaled(156, 255, 1.0f);
        }
    }
    TASK_CTX(ObjKeyPathCtx)->obj->tag &= 0xFF00FFFF;
    TASK_CTX(ObjKeyPathCtx)->obj->tag |= TASK_CTX(ObjKeyPathCtx)->section << 16;
    if (step > 0) {
        puff = ObjSpawnDropAtCurrent(&gFxPuffTemplate, TASK_CTX(ObjKeyPathCtx)->section);
        if (puff != 0) {
            if (TASK_CTX(ObjKeyPathCtx)->obj->flags & gObjFlagActive) {
                SoundPlayScaled(48, 255, 1.0f);
            }
            n -= 2;
            puff->pos.x = n->pos.x;
            puff->pos.y = n->pos.y;
            puff->pos.z = n->pos.z;
            puff->paletteTable = (s32)gFxPaletteTable;
            puff->paletteBase = gFxPaletteBase;
            puff->imageBase = gFxImageBase;
        }
    } else if (step < 0) {
        puff = ObjSpawnDropAtCurrent(&gFxPuffTemplate, TASK_CTX(ObjKeyPathCtx)->section);
        if (puff != 0) {
            n -= 1;
            puff->pos.x = n->pos.x;
            puff->pos.y = n->pos.y;
            puff->pos.z = n->pos.z;
            puff->paletteTable = (s32)gFxPaletteTable;
            puff->paletteBase = gFxPaletteBase;
            puff->imageBase = gFxImageBase;
        }
    }
    TaskSetNext(TASK_CTX(ObjKeyPathCtx)->callback, 1);
}

/* Callback (address built in code) that only calls TaskExit. */
void ObjExitTask(void)
{
    TaskExit();
}

/* Sliding-loop object setup, fast kind: section and item from the tag, home slot,
   velocity 78.2 along its heading, trigger window 0xC800 and run 11520; then
   ObjSlideLoopReset. */
void ObjSlideLoopFastTask(void)
{
    ObjSlideCtx *context = TASK_CTX(ObjSlideCtx);
    TrackSectionData *sectionData;
    s32 base;
    s32 count;

    context->section = OBJ_SECTION(context->obj);
    base = OBJ_TAG_INDEX(context->obj);
    context->idx = base;
    sectionData = gTrackSections[context->section].data;
    count = sectionData->itemCount - base - 1;
    context->points = sectionData->items;
    context->idx = count;
    context->homeSlot = context->obj->slot;
    context->speed = 78.22222f;
    context->velX = context->speed * AngleSinCosLerp(context->obj->angle[1], &context->velZ);
    context->velZ = context->velZ * context->speed;
    TASK_CTX(ObjSlideCtx)->window = 0xC800;
    TASK_CTX(ObjSlideCtx)->runDist = 11520.0f;
    TaskSetNext((u32)ObjSlideLoopReset, 0);
}

/* Same as ObjSlideLoopFastTask with different speed/limit constants. */
/* Sliding-loop object setup, slow kind: section and item from the tag, home slot,
   velocity 27.4 along its heading, trigger window 0x7D00 and run 8960; then
   ObjSlideLoopReset. */
void ObjSlideLoopSlowTask(void)
{
    ObjSlideCtx *context = TASK_CTX(ObjSlideCtx);
    TrackSectionData *sectionData;
    s32 base;
    s32 count;

    context->section = OBJ_SECTION(context->obj);
    base = OBJ_TAG_INDEX(context->obj);
    context->idx = base;
    sectionData = gTrackSections[context->section].data;
    count = sectionData->itemCount - base - 1;
    context->points = sectionData->items;
    context->idx = count;
    context->homeSlot = context->obj->slot;
    context->speed = 27.377777f;
    context->velX = context->speed * AngleSinCosLerp(context->obj->angle[1], &context->velZ);
    context->velZ = context->velZ * context->speed;
    TASK_CTX(ObjSlideCtx)->window = 0x7D00;
    TASK_CTX(ObjSlideCtx)->runDist = 8960.0f;
    TaskSetNext((u32)ObjSlideLoopReset, 0);
}

/* Put the sliding object back at its start item's x/z, reset the run (distance,
   ground key, slot back to home, current section, no ground slot) and wait in
   ObjSlideLoopWait. */
void ObjSlideLoopReset(void)
{
    TASK_CTX(ObjSlideCtx)->obj->pos.x = TASK_CTX(ObjSlideCtx)->points[TASK_CTX(ObjSlideCtx)->idx].pos.x;
    TASK_CTX(ObjSlideCtx)->obj->pos.z = TASK_CTX(ObjSlideCtx)->points[TASK_CTX(ObjSlideCtx)->idx].pos.z;
    TASK_CTX(ObjSlideCtx)->groundHit = 0;
    TASK_CTX(ObjSlideCtx)->groundKey = -1;
    TASK_CTX(ObjSlideCtx)->curSlot = TASK_CTX(ObjSlideCtx)->homeSlot;
    TASK_CTX(ObjSlideCtx)->cell = TASK_CTX(ObjSlideCtx)->section;
    TASK_CTX(ObjSlideCtx)->obj->slot = 0;
    TASK_CTX(ObjSlideCtx)->dist = 0;
    TaskSetNext((u32)ObjSlideLoopWait, 0);
}

/* Start ObjSlideLoopStep once a player is in the window before the object's progress
   (the task's window back, an eighth of it ahead); free the object and end once every
   racer is past its section; otherwise wait a frame. */
void ObjSlideLoopWait(void)
{
    s32 progress = TASK_CTX(ObjSlideCtx)->obj->progress;
    s32 width = TASK_CTX(ObjSlideCtx)->window;

    if (RaceAnyPlayerBetween(progress - width, progress + (width >> 3)) != 0) {
        TaskSetNext((u32)ObjSlideLoopStep, 0);
        return;
    }
    if (TASK_CTX(ObjSlideCtx)->cell < gRacersByPlace[gNumRacers - 1]->section - 1) {
        SceneObject *object = TASK_CTX(ObjSlideCtx)->obj;

        object->flags &= ~gObjFlagHasTask;
        TASK_CTX(ObjSlideCtx)->obj->task = 0;
        ObjFree(TASK_CTX(ObjSlideCtx)->obj);
        TaskSetNext(TASK_CTX(ObjSlideCtx)->callback, -1);
        return;
    }
    TaskSetNext(TASK_CTX(ObjSlideCtx)->callback, 1);
}

/* Slide the object along its velocity until the run distance (dist) reaches the
   limit (runDist), then ObjSlideLoopReset; on ground keep a pointer slot found in
   the section, else fall back to the previous slot. */
void ObjSlideLoopStep(void)
{
    ObjSlideCtx *context = TASK_CTX(ObjSlideCtx);
    float ticks;

    if (context->dist >= context->runDist) {
        TaskSetNext((u32)ObjSlideLoopReset, 0);
        return;
    }
    /* One source line: with -g a line break here would add a nop. */
    ticks = (float)gFrameTicks; context->obj->pos.x += context->velX * ticks;
    context->obj->pos.z += context->velZ * ticks;
    context->dist += context->speed * ticks;
    if (CollGroundHeightSkip(context->obj->pos.x, context->obj->pos.z, &context->cell, (void *)gObjGroundNormalPtr,
                      (TrackItem **)&context->groundHit, &context->groundKey) != 1.17549421e-38f) { /* the normal pointer and groundHit are words here */
        s32 slot = ObjFindTaggedInList((TrackItem *)TASK_CTX(ObjSlideCtx)->groundHit, gCollHitCellIndex, TASK_CTX(ObjSlideCtx)->cell, TASK_CTX(ObjSlideCtx)->obj->slot); /* groundHit is a word field in this context */

        if (slot < 0) {
            TASK_CTX(ObjSlideCtx)->obj->slot = slot;
        } else {
            TASK_CTX(ObjSlideCtx)->obj->slot = TASK_CTX(ObjSlideCtx)->curSlot;
        }
        TASK_CTX(ObjSlideCtx)->curSlot = TASK_CTX(ObjSlideCtx)->obj->slot;
    }
    TaskSetNext(TASK_CTX(ObjSlideCtx)->callback, 1);
}

/* Wait until a player is within 0x25800 of the object's progress; then reset the
   move state, keep the object's section (OBJ_SECTION, tag byte 1) as the cell
   and start
   ObjMoveForwardStep. */
void ObjMoveForwardTask(void)
{
    if (RaceAnyPlayerPast(TASK_CTX(ObjMoveForwardCtx)->obj->progress - 0x25800) != 0) {
        u32 section = OBJ_SECTION(TASK_CTX(ObjMoveForwardCtx)->obj);

        TASK_CTX(ObjMoveForwardCtx)->dist = 0;
        TASK_CTX(ObjMoveForwardCtx)->groundHit = 0;
        TASK_CTX(ObjMoveForwardCtx)->groundKey = -1;
        TASK_CTX(ObjMoveForwardCtx)->groundHit = 0;
        TASK_CTX(ObjMoveForwardCtx)->section = section;
        TaskSetNext((u32)ObjMoveForwardStep, 0);
        return;
    }
    TaskSetNext(TASK_CTX(ObjMoveForwardCtx)->callback, 1);
}

/* Scheduler task moving its object along its heading at
   62.58 units per tick (distance in dist) over the ground,
   easing its height towards the ground (a quarter of the gap when within
   160), keeping its cell counts and ground slot current; frees the object
   while its cell is below the last-place racer's
   section. */
void ObjMoveForwardStep(void)
{
    float speed = 62.5777779f;
    SceneModel *model = TASK_CTX(ObjMoveForwardCtx)->obj->model;
    float yawCos;
    float yawSin;
    float height;
    float y;

    TASK_CTX(ObjMoveForwardCtx)->dist = (s32)((float)TASK_CTX(ObjMoveForwardCtx)->dist + (float)gFrameTicks * speed);
    yawSin = AngleSinCosLerp(TASK_CTX(ObjMoveForwardCtx)->obj->angle[1], &yawCos);
    TASK_CTX(ObjMoveForwardCtx)->obj->pos.x += yawSin * (float)gFrameTicks * speed;
    TASK_CTX(ObjMoveForwardCtx)->obj->pos.z += yawCos * (float)gFrameTicks * speed;
    if (TASK_CTX(ObjMoveForwardCtx)->section < gRacersByPlace[gNumRacers - 1]->section - 1) {
        TASK_CTX(ObjMoveForwardCtx)->obj->flags &= ~gObjFlagHasTask;
        TASK_CTX(ObjMoveForwardCtx)->obj->task = 0;
        ObjFree(TASK_CTX(ObjMoveForwardCtx)->obj);
        TaskSetNext(TASK_CTX(ObjMoveForwardCtx)->callback, -1);
        return;
    }
    gSectionObjCounts[TASK_CTX(ObjMoveForwardCtx)->section]--;
    y = CollGroundHeight(TASK_CTX(ObjMoveForwardCtx)->obj->pos.x, TASK_CTX(ObjMoveForwardCtx)->obj->pos.z, &TASK_CTX(ObjMoveForwardCtx)->section, (void *)gObjGroundNormalPtr, &TASK_CTX(ObjMoveForwardCtx)->groundHit, &TASK_CTX(ObjMoveForwardCtx)->groundKey); /* gObjGroundNormalPtr holds the normal buffer address */
    if (y != 1.17549421e-38f) {
        height = TASK_CTX(ObjMoveForwardCtx)->obj->pos.y;
        y = y - model->min.y * 0.5f - height;
        if ((-160.0f < y) & (y < 160.0f)) {
            TASK_CTX(ObjMoveForwardCtx)->obj->pos.y = height + y * 0.25f;
        } else {
            TASK_CTX(ObjMoveForwardCtx)->obj->pos.y = height + y;
        }
        TASK_CTX(ObjMoveForwardCtx)->obj->slot = ObjFindTaggedInList(TASK_CTX(ObjMoveForwardCtx)->groundHit, gCollHitCellIndex, TASK_CTX(ObjMoveForwardCtx)->section, TASK_CTX(ObjMoveForwardCtx)->obj->slot);
        TASK_CTX(ObjMoveForwardCtx)->obj->progress = TASK_CTX(ObjMoveForwardCtx)->groundHit->progress;
    }
    TASK_CTX(ObjMoveForwardCtx)->obj->tag &= 0xFF00FFFF;
    TASK_CTX(ObjMoveForwardCtx)->obj->tag |= TASK_CTX(ObjMoveForwardCtx)->section << 16;
    gSectionObjCounts[TASK_CTX(ObjMoveForwardCtx)->section]++;
    TaskSetNext(TASK_CTX(ObjMoveForwardCtx)->callback, 1);
}

/* Detach the object from its task, keep 128 and the object's progress in its
   task and end through ObjReleaseEnd. */
void ObjReleaseATask(void)
{
    ObjReleaseCtx *context=TASK_CTX(ObjReleaseCtx);
    SceneObject *object=context->obj;
    object->flags&=~gObjFlagHasTask;
    context->obj->task=0;
    context->wait=128;
    context->progress=context->obj->progress;
    TaskSetNext((u32)(unsigned long)ObjReleaseEnd,1);
}

/* Detach the object from its task, keep 256 and the object's progress in its
   task and end through ObjReleaseEnd. */
void ObjReleaseBTask(void)
{
    ObjReleaseCtx *context=TASK_CTX(ObjReleaseCtx);
    SceneObject *object=context->obj;
    object->flags&=~gObjFlagHasTask;
    context->obj->task=0;
    context->wait=256;
    context->progress=context->obj->progress;
    TaskSetNext((u32)(unsigned long)ObjReleaseEnd,1);
}

/* End the current task. */
void ObjReleaseEnd(void)
{
    TaskSetNext(TASK_CTX(u32)[1],-1);
}

/* Finish the current context step: release the context's object (clearing
   its active flag) and schedule the next callback. */
void ObjSoundZoneTask(void)
{
    SoundZoneCtx *context = TASK_CTX(SoundZoneCtx);
    SceneObject *object;

    if (gGameMode != 3) {
        object = context->d.obj;
        if (object->task == (struct SceneTask *)context) {
            object->task = 0;
            context->d.obj->flags &= ~gObjFlagHasTask;
        }
        TaskSetNext(TASK_CTX(SoundZoneCtx)->callback, -1);
        return;
    }
    context->d.zone = 0;
    context->d.handle = 0;
    context->d.sound = 0;
    context->d.volume = 0;
    if (context->d.zones[context->d.zone].flags & 4) {
        context->d.wait = 0;
        context->d.target = context->d.obj->progress;
    }
    if (context->d.zones[context->d.zone].flags & 6) {
        SoundZoneCtx *current = TASK_CTX(SoundZoneCtx);
        SoundZoneCtx *owner;

        object = current->d.obj;
        owner = (SoundZoneCtx *)object->task;
        if (owner == current) {
            object->task = 0;
            owner->d.obj->flags &= ~gObjFlagHasTask;
        }
    }
    TaskSetNext((u32)ObjSoundZoneStep, 0);
}

/* Sound-zone step: fade the zone's sound with track position and
   distance. Zone flag 2 also turns the music down while the sound plays. */
void ObjSoundZoneStep(void)
{
    SoundZone *zone;
    SoundZoneState *state;
    s32 pos;
    s32 sound;
    s32 musicVolume;
    OffroadSchedulerItem *restoreTask;
    float dist;
    float dist2;

    zone = &TASK_CTX(SoundZoneCtx)->d.zones[TASK_CTX(SoundZoneCtx)->d.zone];
    state = &TASK_CTX(SoundZoneCtx)->d;
    if (zone->sound == 0x28B) {
        gSoundZone28BSteps++;
    }
    pos = gRacers[gPlayerRacers[0]].flags & 8;
    if (gNumPlayers == 2) {
        pos &= gRacers[gPlayerRacers[1]].flags;
    }
    pos |= zone->sound == 0;
    pos |= gGameMode == 4;
    if (!pos) {
        if (TASK_CTX(SoundZoneCtx)->d.wait != 0 && TaskFindClass(TASK_CTX(SoundZoneCtx)->d.wait, -1) == 0) {
            pos = 1;
        }
    }
    if (pos) {
        TaskSetNext((u32)ObjSoundZoneEnd, 0);
        return;
    }
    if (zone->flags & 4) {
        pos = CameraProgressDelta(state->target);
    } else {
        pos = CameraProgressDelta(TASK_CTX(SoundZoneCtx)->d.obj->progress);
    }
    if (pos < zone->lo) {
        state->zone++;
    } else {
        sound = 0;
        if (pos < zone->hi) {
            sound = zone->sound;
        }
        if (sound != 0) {
            if (sound != state->sound) {
                state->handle = SoundPlay(sound);
            }
            if (state->handle != 0) {
                state->sound = gSoundSlotsPtr[state->handle].id;
            } else {
                state->sound = 0;
            }
            if (sound == state->sound) {
                if (pos < 0) {
                    pos += zone->fadeLo;
                    if (pos > 0) {
                        pos = 0;
                    }
                    if (zone->flags & 1) {
                        dist = TASK_CTX(SoundZoneCtx)->d.obj->pos.y - gRacers[gPlayerRacers[0]].pos.y;
                        if (dist < 0.0f) {
                            dist = -dist;
                        }
                        if (gNumPlayers == 2) {
                            dist2 = TASK_CTX(SoundZoneCtx)->d.obj->pos.y - gRacers[gPlayerRacers[1]].pos.y;
                            if (dist2 < 0.0f) {
                                dist2 = -dist2;
                            }
                            if (dist < dist2) {
                                dist2 = dist;
                            }
                            dist = dist2;
                        }
                        pos -= (s32)(dist * gOneOver32);
                        if (pos < zone->lo) {
                            pos = zone->lo;
                        }
                    }
                    state->volume = zone->scaleLo * (float)(pos - zone->lo);
                } else {
                    pos -= zone->fadeHi;
                    if (pos < 0) {
                        pos = 0;
                    }
                    if (zone->flags & 1) {
                        dist = TASK_CTX(SoundZoneCtx)->d.obj->pos.y - gRacers[gPlayerRacers[0]].pos.y;
                        if (dist < 0.0f) {
                            dist = -dist;
                        }
                        if (gNumPlayers == 2) {
                            dist2 = TASK_CTX(SoundZoneCtx)->d.obj->pos.y - gRacers[gPlayerRacers[1]].pos.y;
                            if (dist2 < 0.0f) {
                                dist2 = -dist2;
                            }
                            if (dist < dist2) {
                                dist2 = dist;
                            }
                            dist = dist2;
                        }
                        pos += (s32)(dist * gOneOver32);
                        if (pos > zone->hi) {
                            pos = zone->hi;
                        }
                    }
                    state->volume = zone->scaleHi * (float)(zone->hi - pos);
                }
                if (zone->max < (float)state->volume) {
                    state->volume = zone->max;
                }
                SoundSetVolume(state->handle, state->volume);
                if (zone->flags & 2) {
                    restoreTask = TaskFind((void *)MusicVolumeRestoreTask);
                    if (restoreTask != 0) {
                        TaskKill(restoreTask);
                    }
                    musicVolume = state->volume - 0x10;
                    if (musicVolume <= 0) {
                        musicVolume = 0;
                    }
                    musicVolume = gMusicStartVolume - musicVolume;
                    if (musicVolume <= 0) {
                        musicVolume = 1;
                    }
                    SoundSetVolume(SOUND_MUSIC_SLOT, musicVolume);
                }
            } else {
                if (state->handle != 0 && (zone->flags & 2) && gSoundSlotsPtr->volume < gMusicStartVolume &&
                    TaskFind((void *)MusicVolumeRestoreTask) == 0) {
                    TaskCreate((void *)MusicVolumeRestoreTask, 0x2800);
                }
                state->handle = 0;
                state->sound = 0;
                state->volume = 0;
            }
        } else if (state->handle != 0) {
            if ((zone->flags & 2) && gSoundSlotsPtr->volume < gMusicStartVolume && TaskFind((void *)MusicVolumeRestoreTask) == 0) {
                TaskCreate((void *)MusicVolumeRestoreTask, 0x2800);
            }
            if (state->sound == gSoundSlotsPtr[state->handle].id) {
                SoundStopSlot(state->handle);
            }
            state->handle = 0;
            state->sound = 0;
            state->volume = 0;
        }
    }
    TaskSetNext(TASK_CTX(SoundZoneCtx)->callback, 1);
}

/* The zone table and index are read through the task and through state. */
void ObjSoundZoneEnd(void)
{
    SoundZoneCtx *context=TASK_CTX(SoundZoneCtx);
    /* Retain this state block even if a callback replaces the live context. */
    SoundZoneState *state=&context->d;
    u32 handle;
    if(!(context->d.zones[context->d.zone].flags&4)){
        SceneObject *object=context->d.obj;
        SoundZoneCtx *linked=(SoundZoneCtx *)object->task;
        if(linked==context){
            SceneObject *owner;
            object->task=0;
            owner=linked->d.obj;
            owner->flags&=~gObjFlagHasTask;
        }
    }
    handle=state->handle;
    if(handle){
        if(state->sound==gSoundSlotsPtr[handle].id)SoundStopSlot(handle);
        if((state->zones[state->zone].flags&2) && gSoundSlotsPtr[0].volume<gMusicStartVolume){
            TASK_CTX(SoundZoneCtx)->classMask|=1;
            TaskSetNext((u32)(unsigned long)MusicVolumeRestoreTask,0);
            return;
        }
    }
    TaskSetNext(TASK_CTX(SoundZoneCtx)->callback,-1);
}

/* Meant to turn the music back up by 4 per step after a sound zone turned it
   down. SoundSetVolume scales the raised by the music volume before storing it
   in the slot, and the next step starts from the stored raised, so at the
   default setting (7 of 10) the music gets quieter instead. */

void MusicVolumeRestoreTask(void)
{
    s32 current = gSoundSlotsPtr[0].volume;
    s32 limit = gMusicStartVolume;
    s32 raised;

    if (current >= limit) {
        TaskSetNext(TASK_CTX(u32)[1], -1);
        return;
    }
    raised = current + 4;
    if (limit < raised) raised = limit;
    SoundSetVolume(0, raised);
    TaskSetNext(TASK_CTX(u32)[1], 1);
}

/* Detach the task's object from it (gObjFlagHasTask, task link), free the object and end the task. */
void ObjRemoveTask(void)
{
    SceneTask *context=TASK_CTX(SceneTask);
    SceneObject *object=context->obj;
    object->flags&=~gObjFlagHasTask;
    context->obj->task=0;
    ObjFree(context->obj);
    TaskSetNext(TASK_CTX(SceneTask)->callback,-1);
}

/* Detach the task's object from it (gObjFlagHasTask, task link) and end the task; the object stays. */
void ObjDetachExit(void)
{
    SceneTask *context=TASK_CTX(SceneTask);
    SceneObject *object=context->obj;
    object->flags&=~gObjFlagHasTask;
    context->obj->task=0;
    TaskSetNext(context->callback,-1);
}

/* Empty stub. */
void ObjTaskUnused1(void)
{
}

/* Hover-run setup: run distance 0, section from the tag, speed -46.9 * (1.25 +- 0.5
   random), no ground hit or sound; then ObjHoverRunWait. */
void ObjHoverRunTask(void)
{
    TASK_CTX(ObjHoverCtx)->dist = 0;
    TASK_CTX(ObjHoverCtx)->section = OBJ_SECTION(TASK_CTX(ObjHoverCtx)->obj);
    TASK_CTX(ObjHoverCtx)->speed = (RandSigned() * 0.5f + 1.25f) * -46.933334f;
    TASK_CTX(ObjHoverCtx)->groundHit = 0;
    TASK_CTX(ObjHoverCtx)->groundKey = -1;
    TASK_CTX(ObjHoverCtx)->sound = 0;
    TaskSetNext((u32)ObjHoverRunWait, 0);
}

/* Wait until a player reaches the sector before the object's (task word 8), then
   start ObjHoverRunStep. */
void ObjHoverRunWait(void)
{
    if (RaceAnyPlayerAtSector(TASK_CTX(u32)[8] - 1) != 0) {
        TaskSetNext((u32)ObjHoverRunStep, 0);
        return;
    }
    TaskSetNext(TASK_CTX(u32)[1], 1);
}

#undef CTX
#define CTX TASK_CTX(ObjHoverCtx)
#undef OBJ
#define OBJ TASK_CTX(ObjHoverCtx)->obj

/* Scheduler task driving its object over the ground at speed per tick
   along its heading: keeps its cell counts and
   ground slot current, eases its height towards 96 above the ground (at
   most 32 per tick), starts sound 129 when CameraProgressDelta reports it within
   9600, and frees it after 32000 units. */
void ObjHoverRunStep(void)
{
    float step;
    float dist;
    float height;

    dist = CTX->dist;
    if (dist >= 32000.0f) {
        OBJ->flags &= ~gObjFlagHasTask;
        OBJ->task = 0;
        ObjFree(OBJ);
        TaskSetNext(CTX->callback, -1);
        return;
    }
    step = CTX->speed * (float)gFrameTicks;
    CTX->dist = dist + step;
    MtxEuler(OBJ->angle, gScratchMtx->m);
    OBJ->pos.x += gScratchMtx->m[0][2] * step;
    OBJ->pos.z += gScratchMtx->m[2][2] * step;
    gSectionObjCounts[CTX->section]--;
    step = CollGroundHeightSkip(OBJ->pos.x, OBJ->pos.z, &CTX->section, (void *)gObjGroundNormalPtr, (TrackItem **)&CTX->groundHit, &CTX->groundKey); /* the normal pointer and groundHit are words here */
    if (step != 1.17549421e-38f) {
        OBJ->slot = ObjFindTaggedInList((TrackItem *)CTX->groundHit, gCollHitCellIndex, CTX->section, OBJ->slot); /* groundHit is a word field in this context */
        OBJ->progress = ((TrackItem *)CTX->groundHit)->progress;
        height = OBJ->pos.y;
        step = height - step - 96.0f;
        if (step < -32.0f) {
            OBJ->pos.y = height + 32.0f;
        } else if (step > 32.0f) {
            OBJ->pos.y = height - 32.0f;
        } else {
            OBJ->pos.y = height - step;
        }
    }
    OBJ->tag &= 0xFF00FFFF;
    OBJ->tag |= CTX->section << 16;
    gSectionObjCounts[CTX->section]++;
    if (CTX->sound == 0 && CameraProgressDelta(OBJ->progress) < 9600 && gSoundSlotsPtr[CTX->sound].id != 129) {
        CTX->sound = SoundPlayScaled(129, 255, 1.0f);
    }
    TaskSetNext(CTX->callback, 1);
}
