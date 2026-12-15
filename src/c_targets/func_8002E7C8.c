/* kmc-flags: -g */
#include "offroad_object.h"
#include "offroad_race.h"
#include "offroad_collision.h"
#include "offroad_draw.h"
extern s32 gObjGroundNormalPtr;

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
