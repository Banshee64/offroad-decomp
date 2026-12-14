/* kmc-flags: -g */
#include "offroad_object.h"
extern ObjPointPathCtx *gCurrentTask; /* current scheduler context */
extern s32 gFrameTicks;
extern u32 gObjFlagHasTask;
extern s32 gObjGroundNormalPtr;
extern s32 gCollHitCellIndex;
extern s32 ObjFollowPoints(s32, float);
extern float CollGroundHeightSkip(float, float, s32 *, s32, TrackItem **, s32 *);
extern s32 ObjFindTaggedInList(TrackItem *, s32, s32, s32);
extern void ObjFree(SceneObject *);
extern void ObjListMoveToLinked(SceneObject *);
extern void TaskSetNext(u32 callback, s32 delay);

/* Spin the object 3 degrees per tick while it follows its point list (period 2,
   rate 0.5), keeping its ground slot up to date; at the end of the list free it
   and end the task. */
void ObjSpinPathStep(void)
{
    s32 unused[2]; /* unused; reproduces the retail 8-byte frame slot */
    float ground;

    ground = gFrameTicks * 35791396.0f;
    gCurrentTask->obj->angle[1] += (s32)ground;
    if (ObjFollowPoints(2, 0.5f) != 0) {
        SceneObject *object = gCurrentTask->obj;

        object->flags &= ~gObjFlagHasTask;
        gCurrentTask->obj->task = 0;
        ObjFree(gCurrentTask->obj);
        TaskSetNext(gCurrentTask->callback, -1);
        return;
    }
    ground = CollGroundHeightSkip(gCurrentTask->obj->pos.x, gCurrentTask->obj->pos.z, &gCurrentTask->section, gObjGroundNormalPtr,
                           &gCurrentTask->groundHit, &gCurrentTask->groundKey);
    if (ground != 1.17549421e-38f) {
        s32 slot = ObjFindTaggedInList(gCurrentTask->groundHit, gCollHitCellIndex, gCurrentTask->section, gCurrentTask->obj->slot);
        register u32 mask = 0x80000000; /* kept in a register: retail tests with AND, not a sign branch */

        if (slot < 0 && (gCurrentTask->obj->slot & mask)) {
            ObjListMoveToLinked(gCurrentTask->obj);
        }
        gCurrentTask->obj->slot = slot;
    }
    TaskSetNext(gCurrentTask->callback, 1);
}
