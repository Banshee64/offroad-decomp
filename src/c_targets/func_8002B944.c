/* kmc-flags: -g */
#include "offroad_object.h"
extern void ObjRiseReset(void);

/* Rising-object setup: section and item index from the object's tag, alpha 0xA0,
   the section's item list counted back from the end, and the home ground slot (a
   slot that is a pointer reads halfword 12 of its record); then ObjRiseReset. */
void ObjRiseLoopTask(void)
{
    TrackSectionData *sectionData;
    s32 slot;
    s32 count;

    TASK_CTX(ObjRiseCtx)->section = OBJ_SECTION(TASK_CTX(ObjRiseCtx)->obj);
    TASK_CTX(ObjRiseCtx)->idx = OBJ_TAG_INDEX(TASK_CTX(ObjRiseCtx)->obj);
    TASK_CTX(ObjRiseCtx)->obj->alpha = 0x600000A0;
    sectionData = gTrackSections[TASK_CTX(ObjRiseCtx)->section].data;
    count = sectionData->itemCount - TASK_CTX(ObjRiseCtx)->idx - 1;
    TASK_CTX(ObjRiseCtx)->points = sectionData->items;
    TASK_CTX(ObjRiseCtx)->idx = count;
    slot = TASK_CTX(ObjRiseCtx)->obj->slot;
    if (slot < 0) {
        /* A KSEG0 pointer (negative as s32) instead of an index. */
        slot = ((s16 *)slot)[12];
    }
    TASK_CTX(ObjRiseCtx)->homeSlot = slot;
    TaskSetNext((u32)ObjRiseReset, 0);
}
