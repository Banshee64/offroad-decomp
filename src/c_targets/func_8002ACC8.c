/* kmc-flags: -g */
#include "offroad_object.h"

/* ObjFlyPathCtx (offroad_object.h) as ObjFlyPathStep uses it: 0x28 holds
 * CollGroundHeight's hit item, which the shared header types as a float
 * (the start task zeroes it as one). */
typedef struct Ctx Ctx;
struct Ctx {
    GAME_TASK_HEAD
    /* 0x14 */ SceneObject *obj;
    /* 0x18 */ s32 unk18;
    /* 0x1C */ s32 section;
    /* 0x20 */ s32 unk20;
    /* 0x24 */ s32 exitTurn;
    /* 0x28 */ TrackItem *groundHit;
    /* 0x2C */ float speed;
    /* 0x30 */ s32 soundStarted;
    /* 0x34 */ s32 groundKey;
    /* 0x38 */ s32 count;
    /* 0x3C */ TrackObjPoint *path;
    /* 0x40 */ s32 idx;
}; /* 0x44 bytes */

extern Ctx *gCurrentTask; /* current scheduler context */
extern s32 gFrameTicks;
extern float *gScratchMtx; /* 3x4 matrix */
extern RacerVec3 *gXformVertsPtr;
extern s32 *gSectionObjCounts;
extern s32 gObjGroundNormalPtr, gCollHitCellIndex;
extern float FloatRecipSafe(float);
extern s32 AngleAtan2Lerp(float, float);
extern s32 AngleAsinLerp(float);
extern void MtxEuler(s32 *, float *);
extern float CollGroundHeight(float, float, s32 *, s32, TrackItem **, s32 *);
extern s32 ObjFindTaggedInList(TrackItem *, s32, s32, s32);
extern s32 CameraProgressDelta(s32);
extern void TaskCreate(void (*)(void), u32);
extern void ObjFlyPathExit(void), ObjFlySoundTask(void);
extern void TaskSetNext(u32 callback, s32 delay);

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
    float d;
    float s;
    s32 i;

    if (gCurrentTask->idx >= gCurrentTask->count - 1) {
        TaskSetNext((u32)ObjFlyPathExit, 0);
        return;
    }
    path = gCurrentTask->path;
    gXformVertsPtr[0].x = path[gCurrentTask->idx + 1].x - path[gCurrentTask->idx].x;
    gXformVertsPtr[0].y = path[gCurrentTask->idx + 1].y - path[gCurrentTask->idx].y;
    gXformVertsPtr[0].z = path[gCurrentTask->idx + 1].z - path[gCurrentTask->idx].z;
    gXformVertsPtr[1].x = gCurrentTask->obj->pos.x - path[gCurrentTask->idx].x;
    gXformVertsPtr[1].y = gCurrentTask->obj->pos.y - 320.0f - path[gCurrentTask->idx].y;
    gXformVertsPtr[1].z = gCurrentTask->obj->pos.z - path[gCurrentTask->idx].z;
    a = path[gCurrentTask->idx + 1].dist - path[gCurrentTask->idx].dist;
    d = (gXformVertsPtr[0].x * gXformVertsPtr[1].x + gXformVertsPtr[0].y * gXformVertsPtr[1].y + gXformVertsPtr[0].z * gXformVertsPtr[1].z) * FloatRecipSafe(a) - a;
    if (d >= 0.0f) {
        if (++gCurrentTask->idx >= gCurrentTask->count - 1) {
            TaskSetNext((u32)ObjFlyPathExit, 0);
            return;
        }
        while ((a = path[gCurrentTask->idx + 1].dist - path[gCurrentTask->idx].dist) <= d) {
            d -= a;
            if (++gCurrentTask->idx >= gCurrentTask->count - 1) {
                TaskSetNext((u32)ObjFlyPathExit, 0);
                return;
            }
        }
        gXformVertsPtr[0].x = path[gCurrentTask->idx + 1].x - path[gCurrentTask->idx].x;
        gXformVertsPtr[0].y = path[gCurrentTask->idx + 1].y - path[gCurrentTask->idx].y;
        gXformVertsPtr[0].z = path[gCurrentTask->idx + 1].z - path[gCurrentTask->idx].z;
    }
    gCurrentTask->obj->angle[1] = AngleAtan2Lerp(gXformVertsPtr[0].x, gXformVertsPtr[0].z);
    gCurrentTask->obj->angle[0] = AngleAsinLerp(gXformVertsPtr[0].y * FloatRecipSafe(a));
    a = 0.0f;
    if (gCurrentTask->idx + 3 < gCurrentTask->count - 1) {
        i = gCurrentTask->idx - 1;
        if (i > 0) {
            gXformVertsPtr[0].x = path[i + 1].x - path[i].x;
            gXformVertsPtr[0].z = path[i + 1].z - path[i].z;
            a = (float)AngleAtan2Lerp(gXformVertsPtr[0].x, gXformVertsPtr[0].z) - (float)gCurrentTask->obj->angle[1] + a;
            for (i = 1; i < 3; i++) {
                gXformVertsPtr[0].x = path[gCurrentTask->idx + i + 1].x - path[gCurrentTask->idx + i].x;
                gXformVertsPtr[0].z = path[gCurrentTask->idx + i + 1].z - path[gCurrentTask->idx + i].z;
                a += (float)AngleAtan2Lerp(gXformVertsPtr[0].x, gXformVertsPtr[0].z) - (float)gCurrentTask->obj->angle[1];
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
        if ((gCurrentTask->obj->angle[2] += i) > 0x1C71C728) {
            gCurrentTask->obj->angle[2] = 0x1C71C728;
        }
    } else if (a < 0.0f) {
        if ((gCurrentTask->obj->angle[2] -= i) < (s32)0xE38E38D8) {
            gCurrentTask->obj->angle[2] = 0xE38E38D8;
        }
    } else if (gCurrentTask->obj->angle[2] >= i) {
        gCurrentTask->obj->angle[2] -= i;
    } else if (gCurrentTask->obj->angle[2] <= -i) {
        gCurrentTask->obj->angle[2] += i;
    } else {
        gCurrentTask->obj->angle[2] = 0;
    }
    MtxEuler(gCurrentTask->obj->angle, gScratchMtx);
    s = gFrameTicks * gCurrentTask->speed;
    if (d > 0.0f) {
        s += d;
        gCurrentTask->obj->pos.x = path[gCurrentTask->idx].x + gScratchMtx[2] * s;
        gCurrentTask->obj->pos.y = path[gCurrentTask->idx].y + 320.0f + gScratchMtx[6] * s;
        gCurrentTask->obj->pos.z = path[gCurrentTask->idx].z + gScratchMtx[10] * s;
    } else {
        gCurrentTask->obj->pos.x += gScratchMtx[2] * s;
        gCurrentTask->obj->pos.y += gScratchMtx[6] * s;
        gCurrentTask->obj->pos.z += gScratchMtx[10] * s;
    }
    gSectionObjCounts[gCurrentTask->section]--;
    if (CollGroundHeight(gCurrentTask->obj->pos.x, gCurrentTask->obj->pos.z, &gCurrentTask->section, gObjGroundNormalPtr, &gCurrentTask->groundHit, &gCurrentTask->groundKey) != 1.1754942e-38f) {
        gCurrentTask->obj->slot = ObjFindTaggedInList(gCurrentTask->groundHit, gCollHitCellIndex, gCurrentTask->section, gCurrentTask->obj->slot);
        gCurrentTask->obj->progress = gCurrentTask->groundHit->progress;
    }
    if (gCurrentTask->soundStarted == 0 && CameraProgressDelta(gCurrentTask->obj->progress) < 19200) {
        gCurrentTask->soundStarted = 1;
        TaskCreate(ObjFlySoundTask, 0x2800);
    }
    gCurrentTask->obj->tag &= 0xFF00FFFF;
    gCurrentTask->obj->tag |= gCurrentTask->section << 16;
    gSectionObjCounts[gCurrentTask->section]++;
    TaskSetNext(gCurrentTask->callback, 1);
}
