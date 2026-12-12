/* kmc-flags: -g */
#include "offroad_object.h"
extern ObjRiseCtx *gCurrentTask; /* current scheduler context */
extern void TaskSetNext(u32 callback, s32 delay);
extern TrackSection *gTrackSections;
extern void ObjRiseReset(void);

void ObjRiseLoopTask(void)
{
    TrackSectionData *data;
    s32 value;
    s32 count;

    gCurrentTask->section = OBJ_SECTION(gCurrentTask->obj);
    gCurrentTask->idx = OBJ_TAG_INDEX(gCurrentTask->obj);
    gCurrentTask->obj->alpha = 0x600000A0;
    data = gTrackSections[gCurrentTask->section].data;
    count = data->itemCount - gCurrentTask->idx - 1;
    gCurrentTask->points = data->items;
    gCurrentTask->idx = count;
    value = gCurrentTask->obj->slot;
    if (value < 0) {
        /* A KSEG0 pointer (negative as s32) instead of an index. */
        value = ((s16 *)value)[12];
    }
    gCurrentTask->homeSlot = value;
    TaskSetNext((u32)ObjRiseReset, 0);
}
