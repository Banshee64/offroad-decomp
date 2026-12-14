/* kmc-flags: -g */
#include "offroad_object.h"
extern ObjRiseCtx *gCurrentTask; /* current scheduler context */
extern void TaskSetNext(u32 callback, s32 delay);
extern TrackSection *gTrackSections;
extern void ObjRiseReset(void);

/* Rising-object setup: section and item index from the object's tag, alpha 0xA0,
   the section's item list counted back from the end, and the home ground slot (a
   slot that is a pointer reads halfword 12 of its record); then ObjRiseReset. */
void ObjRiseLoopTask(void)
{
    TrackSectionData *sectionData;
    s32 slot;
    s32 count;

    gCurrentTask->section = OBJ_SECTION(gCurrentTask->obj);
    gCurrentTask->idx = OBJ_TAG_INDEX(gCurrentTask->obj);
    gCurrentTask->obj->alpha = 0x600000A0;
    sectionData = gTrackSections[gCurrentTask->section].data;
    count = sectionData->itemCount - gCurrentTask->idx - 1;
    gCurrentTask->points = sectionData->items;
    gCurrentTask->idx = count;
    slot = gCurrentTask->obj->slot;
    if (slot < 0) {
        /* A KSEG0 pointer (negative as s32) instead of an index. */
        slot = ((s16 *)slot)[12];
    }
    gCurrentTask->homeSlot = slot;
    TaskSetNext((u32)ObjRiseReset, 0);
}
