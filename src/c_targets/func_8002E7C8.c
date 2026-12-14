/* kmc-flags: -g */
#include "offroad_object.h"
extern ObjMoveForwardCtx *gCurrentTask; /* current scheduler context */
extern u32 gObjFlagHasTask;
extern s32 gFrameTicks;
extern s32 *gSectionObjCounts;
extern s32 gObjGroundNormalPtr;
extern s32 gCollHitCellIndex;
extern s32 gNumRacers;
extern Racer *gRacersByPlace[];
extern void ObjFree(SceneObject *);
extern float AngleSinCosLerp(s32, float *);
extern float CollGroundHeight(float, float, s32 *, s32, TrackItem **, s32 *);
extern s32 ObjFindTaggedInList(TrackItem *, s32, s32, s32);
extern void TaskSetNext(u32 callback, s32 delay);

/* Scheduler task moving its object along its heading at
   62.58 units per tick (distance in dist) over the ground,
   easing its height towards the ground (a quarter of the gap when within
   160), keeping its cell counts and ground slot current; frees the object
   while its cell is below the last-place racer's
   section. */
void ObjMoveForwardStep(void)
{
    float speed = 62.5777779f;
    SceneModel *model = gCurrentTask->obj->model;
    float yawCos;
    float yawSin;
    float height;
    float y;

    gCurrentTask->dist = (s32)((float)gCurrentTask->dist + (float)gFrameTicks * speed);
    yawSin = AngleSinCosLerp(gCurrentTask->obj->angle[1], &yawCos);
    gCurrentTask->obj->pos.x += yawSin * (float)gFrameTicks * speed;
    gCurrentTask->obj->pos.z += yawCos * (float)gFrameTicks * speed;
    if (gCurrentTask->section < gRacersByPlace[gNumRacers - 1]->section - 1) {
        gCurrentTask->obj->flags &= ~gObjFlagHasTask;
        gCurrentTask->obj->task = 0;
        ObjFree(gCurrentTask->obj);
        TaskSetNext(gCurrentTask->callback, -1);
        return;
    }
    gSectionObjCounts[gCurrentTask->section]--;
    y = CollGroundHeight(gCurrentTask->obj->pos.x, gCurrentTask->obj->pos.z, &gCurrentTask->section, gObjGroundNormalPtr, &gCurrentTask->groundHit, &gCurrentTask->groundKey);
    if (y != 1.17549421e-38f) {
        height = gCurrentTask->obj->pos.y;
        y = y - model->min.y * 0.5f - height;
        if ((-160.0f < y) & (y < 160.0f)) {
            gCurrentTask->obj->pos.y = height + y * 0.25f;
        } else {
            gCurrentTask->obj->pos.y = height + y;
        }
        gCurrentTask->obj->slot = ObjFindTaggedInList(gCurrentTask->groundHit, gCollHitCellIndex, gCurrentTask->section, gCurrentTask->obj->slot);
        gCurrentTask->obj->progress = gCurrentTask->groundHit->progress;
    }
    gCurrentTask->obj->tag &= 0xFF00FFFF;
    gCurrentTask->obj->tag |= gCurrentTask->section << 16;
    gSectionObjCounts[gCurrentTask->section]++;
    TaskSetNext(gCurrentTask->callback, 1);
}
