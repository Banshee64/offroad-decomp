/* kmc-flags: -g */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_object.h"

extern SceneTask *gCurrentTask; /* current scheduler context */
extern u8 gLaunchedPieceTemplate[];
extern s32 gParticlePaletteBase;
extern s32 gParticleImageBase;
extern s32 gParticlePaletteTable;
extern u32 gObjFlagHasTask;
extern s32 *gSectionObjCounts;
extern SceneObject *ObjAlloc(u8 *);
extern void ObjAdd(SceneObject *);
extern SceneTask *TaskCreate(void (*callback)(void), u32 mask);
extern void ObjDropTask(void);

/* Allocate an object, copy position and fields from the current context's
   object, count it in gSectionObjCounts[slot] and attach a ObjDropTask task. */
SceneObject *ObjSpawnDropAtCurrent(u8 *model, s32 slot)
{
    SceneObject *object = ObjAlloc(model);
    SceneObject *source = gCurrentTask->obj;
    SceneTask *task;

    if (object != 0) {
        if (model == gLaunchedPieceTemplate) {
            object->alpha = 0x60000290;
        }
        object->pos.x = source->pos.x;
        object->pos.y = source->pos.y;
        object->pos.z = source->pos.z;
        object->slot = source->slot;
        object->prevSlot = source->prevSlot;
        object->progress = source->progress;
        object->tag = source->tag;
        object->angle[2] = 0;
        object->angle[1] = 0;
        object->angle[0] = 0;
        object->paletteTable = gParticlePaletteTable;
        object->paletteBase = gParticlePaletteBase;
        object->imageBase = gParticleImageBase;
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
