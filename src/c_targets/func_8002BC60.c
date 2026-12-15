/* kmc-flags: -g */
#include "offroad_object.h"
#include "offroad_race.h"
#include "offroad_collision.h"
extern s32 gObjGroundNormalPtr;
extern s32 ObjFollowPoints(s32, float);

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
