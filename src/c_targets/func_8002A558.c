/* kmc-flags: -g */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_types.h"
extern s32 gFxSheetData;
extern s32 gSharedFxAsset;
extern s32 gFxSheetPalette;
extern u32 gObjFlagHasTask;
extern s32 *gSectionObjCounts;
extern u32 *ObjAlloc(u8 *);
extern void ObjAdd(u32 *);
extern u32 *TaskCreate(void (*callback)(void), u32 mask);
extern void ObjDropTask(void);

/* Like ObjCloneCurrent, but copying from an explicit source object. */
u32 *ObjCloneFrom(u8 *model, s32 slot, u32 *source)
{
    u32 *object = ObjAlloc(model);
    u32 *task;

    if (object != 0) {
        object[6] = source[6];
        object[17] = 0;
        object[16] = 0;
        object[15] = 0;
        ((float *)object)[12] = ((float *)source)[12];
        ((float *)object)[13] = ((float *)source)[13];
        ((float *)object)[14] = ((float *)source)[14];
        object[2] = source[2];
        object[8] = source[8];
        object[18] = gFxSheetData;
        object[19] = gSharedFxAsset;
        object[20] = gFxSheetPalette;
        object[5] |= 0x01001000;
        ObjAdd(object);
        gSectionObjCounts[slot]++;
        task = TaskCreate(ObjDropTask, 0x2800);
        if (task != 0) {
            object[22] = (u32)task;
            object[5] |= gObjFlagHasTask;
            task[5] = (u32)object;
            task[6] = 0;
            task[7] = 0;
            task[8] = 0;
        }
    }
    return object;
}
