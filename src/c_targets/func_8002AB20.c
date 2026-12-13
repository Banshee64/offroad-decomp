/* kmc-flags: -g */
#include "offroad_object.h"

extern ObjFlyPathCtx *gCurrentTask; /* current scheduler context */
/* Read as an array: an [0] load stays after the context field stores
   (a plain scalar global load would be scheduled above them). */
extern s32 *gFlyPathPoints[]; /* point list: count, then 4-float points */
extern RacerVec3 *gXformVertsPtr;
extern s32 RaceAnyPlayerPast(s32);
extern s32 AngleAtan2Lerp(float, float);
extern float FloatRecipSafe(float);
extern s32 AngleAsinLerp(float);
extern void TaskSetNext(u32 callback, s32 delay);
extern void ObjFlyPathStep(void);

void ObjFlyPathStartTask(void)
{
    if (RaceAnyPlayerPast(gCurrentTask->obj->progress - 0x10680) != 0) {
        ObjFlyPathCtx *context = gCurrentTask;
        u32 value = OBJ_SECTION(context->obj);
        s32 *list;
        s32 count;
        TrackObjPoint *p;
        float w;

        context->speed = 156.44444f;
        context->groundHit = 0;
        list = gFlyPathPoints[0];
        context->exitTurn = 0;
        context->soundStarted = 0;
        context->groundKey = -1;
        context->section = value;
        count = *list++;
        context->path = (TrackObjPoint *)list;
        context->idx = 0;
        context->count = count;
        p = context->path;
        context->obj->pos.x = p[0].x;
        context->obj->pos.y = p[0].y + 320.0f;
        context->obj->pos.z = p[0].z;
        gXformVertsPtr->x = p[1].x - p[0].x;
        gXformVertsPtr->y = p[1].y - p[0].y;
        gXformVertsPtr->z = p[1].z - p[0].z;
        w = p[1].dist - p[0].dist;
        gCurrentTask->obj->angle[1] = AngleAtan2Lerp(gXformVertsPtr->x, gXformVertsPtr->z);
        gCurrentTask->obj->angle[0] = AngleAsinLerp(gXformVertsPtr->y * FloatRecipSafe(w));
        gCurrentTask->obj->angle[2] = 0x1C71C728;
        gCurrentTask->obj->flags &= ~0x11;
        TaskSetNext((u32)ObjFlyPathStep, 0);
        return;
    }
    TaskSetNext(gCurrentTask->callback, 1);
}
