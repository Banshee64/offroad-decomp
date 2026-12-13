/* kmc-flags: -g */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_object.h"

extern s32 gFxSheetData;
extern s32 gFxPaletteBase;
extern s32 gFxImageBase;
extern u32 gObjFlagHasTask;
extern s32 *gSectionObjCounts;
extern SceneObject *ObjAlloc(u8 *);
extern void ObjAdd(SceneObject *);
extern SceneTask *TaskCreate(void (*callback)(void), u32 mask);
extern void ObjDropTask(void);

/* Like ObjSpawnDropAtCurrent, but copying from an explicit source object. */
SceneObject *ObjSpawnDropAt(u8 *model, s32 slot, SceneObject *source)
{
    SceneObject *object = ObjAlloc(model);
    SceneTask *task;

    if (object != 0) {
        object->tag = source->tag;
        object->angle[2] = 0;
        object->angle[1] = 0;
        object->angle[0] = 0;
        object->pos.x = source->pos.x;
        object->pos.y = source->pos.y;
        object->pos.z = source->pos.z;
        object->slot = source->slot;
        object->progress = source->progress;
        object->paletteTable = gFxSheetData;
        object->paletteBase = gFxPaletteBase;
        object->imageBase = gFxImageBase;
        object->flags |= 0x01001000;
        ObjAdd(object);
        gSectionObjCounts[slot]++;
        task = TaskCreate(ObjDropTask, 0x2800);
        if (task != 0) {
            object->task = task;
            object->flags |= gObjFlagHasTask;
            task->obj = object;
            task->vel[0] = 0;
            task->vel[1] = 0;
            task->vel[2] = 0;
        }
    }
    return object;
}
