/* kmc-flags: -g */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_types.h"

typedef struct {
    float x, y, z;
} Vec3f;

typedef struct SceneObject {
    u8 pad0[0x8];
    u32 slot;
    u8 padC[0x10 - 0xC];
    u32 prevSlot;
    u32 flags;
    u32 tag;
    u8 pad1C[0x20 - 0x1C];
    u32 progress;
    u8 pad24[0x30 - 0x24];
    Vec3f pos;
    u32 angle[3];
    u32 unk48;
    u32 texels;
    u32 palette;
    u8 pad54[0x58 - 0x54];
    struct Task *task;
    u32 alpha;
} SceneObject;

typedef struct Task {
    u8 pad0[0x14];
    SceneObject *obj;
    u32 unk18;
    u32 unk1C;
    u32 unk20;
} Task;

extern Task *gCurrentTask; /* current scheduler context */
extern u8 gLaunchedPieceTemplate[];
extern s32 gParticleTexels;
extern s32 gParticlePalette;
extern s32 D_8006E658;
extern u32 gObjFlagHasTask;
extern s32 *gSectionObjCounts;
extern SceneObject *ObjAlloc(u8 *);
extern void ObjAdd(SceneObject *);
extern Task *TaskCreate(void (*callback)(void), u32 mask);
extern void ObjDropTask(void);

/* Allocate an object, copy position and fields from the current context's
   object, count it in gSectionObjCounts[slot] and attach a ObjDropTask task. */
SceneObject *ObjCloneCurrent(u8 *model, s32 slot)
{
    SceneObject *object = ObjAlloc(model);
    SceneObject *source = gCurrentTask->obj;
    Task *task;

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
        object->unk48 = D_8006E658;
        object->texels = gParticleTexels;
        object->palette = gParticlePalette;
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
