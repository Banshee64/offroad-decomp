/* kmc-flags: -g */
#include "offroad_object.h"
#include "offroad_race.h"
#include "offroad_collision.h"
#include "offroad_draw.h"

extern s32 gObjGroundNormalPtr;
extern float FloatRecipSafe(float);
extern s32 AngleAsinLerp(float);
extern s32 CameraProgressDelta(s32);
extern void ObjFlyPathExit(void), ObjFlySoundTask(void);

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
