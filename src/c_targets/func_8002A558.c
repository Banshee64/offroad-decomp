/* kmc-flags: -g */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_scene.h"

struct SceneTask {
    u8 unk0[0x14];
    SceneObject *obj;
    s32 unk18;
    s32 unk1C;
    s32 unk20;
};
typedef struct SceneTask Task;

extern s32 gFxSheetData;
extern s32 gSharedFxAsset;
extern s32 gFxSheetPalette;
extern u32 gObjFlagHasTask;
extern s32 *gSectionObjCounts;
extern SceneObject *ObjAlloc(u8 *);
extern void ObjAdd(SceneObject *);
extern Task *TaskCreate(void (*callback)(void), u32 mask);
extern void ObjDropTask(void);

/* Like ObjCloneCurrent, but copying from an explicit source object. */
SceneObject *ObjCloneFrom(u8 *model, s32 slot, SceneObject *source)
{
    SceneObject *object = ObjAlloc(model);
    Task *task;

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
        object->paletteBase = gSharedFxAsset;
        object->imageBase = gFxSheetPalette;
        object->flags |= 0x01001000;
        ObjAdd(object);
        gSectionObjCounts[slot]++;
        task = TaskCreate(ObjDropTask, 0x2800);
        if (task != 0) {
            object->task = task;
            object->flags |= gObjFlagHasTask;
            task->obj = object;
            task->unk18 = 0;
            task->unk1C = 0;
            task->unk20 = 0;
        }
    }
    return object;
}
