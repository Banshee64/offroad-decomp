/* kmc-flags: -g */
#include "offroad_object.h"
extern ObjSlideCtx *gCurrentTask; /* current scheduler context */
extern void TaskSetNext(u32 callback, s32 delay);
extern TrackSection *gTrackSections;
extern float AngleSinCosLerp(s32, float *);
extern void ObjSlideLoopReset(void);

void ObjSlideLoopFastTask(void)
{
    ObjSlideCtx *context = gCurrentTask;
    TrackSectionData *data;
    s32 base;
    s32 count;

    context->section = OBJ_SECTION(context->obj);
    base = OBJ_TAG_INDEX(context->obj);
    context->idx = base;
    data = gTrackSections[context->section].data;
    count = data->itemCount - base - 1;
    context->points = data->items;
    context->idx = count;
    context->homeSlot = context->obj->slot;
    context->speed = 78.22222f;
    context->velX = context->speed * AngleSinCosLerp(context->obj->angle[1], &context->velZ);
    context->velZ = context->velZ * context->speed;
    gCurrentTask->window = 0xC800;
    gCurrentTask->runDist = 11520.0f;
    TaskSetNext((u32)ObjSlideLoopReset, 0);
}
