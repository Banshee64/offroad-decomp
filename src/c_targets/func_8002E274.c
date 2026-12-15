/* kmc-flags: -g */
#include "offroad_object.h"
#include "offroad_draw.h"
extern void ObjSlideLoopReset(void);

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
