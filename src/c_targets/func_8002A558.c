/* kmc-flags: -g */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_types.h"

typedef struct Task Task;

typedef struct {
    u8 unk0[0x8];
    s32 unk8;
    u8 unkC[0x14 - 0xC];
    u32 flags;
    s32 tag;
    u8 unk1C[0x20 - 0x1C];
    s32 progress;
    u8 unk24[0x30 - 0x24];
    float pos[3];
    s32 angle[3];
    s32 sheet;
    s32 image;
    s32 palette;
    u8 unk54[0x58 - 0x54];
    Task *task;
} Obj;

struct Task {
    u8 unk0[0x14];
    Obj *obj;
    s32 unk18;
    s32 unk1C;
    s32 unk20;
};

extern s32 gFxSheetData;
extern s32 gSharedFxAsset;
extern s32 gFxSheetPalette;
extern u32 gObjFlagHasTask;
extern s32 *gSectionObjCounts;
extern Obj *ObjAlloc(u8 *);
extern void ObjAdd(Obj *);
extern Task *TaskCreate(void (*callback)(void), u32 mask);
extern void ObjDropTask(void);

/* Like ObjCloneCurrent, but copying from an explicit source object. */
Obj *ObjCloneFrom(u8 *model, s32 slot, Obj *source)
{
    Obj *object = ObjAlloc(model);
    Task *task;

    if (object != 0) {
        object->tag = source->tag;
        object->angle[2] = 0;
        object->angle[1] = 0;
        object->angle[0] = 0;
        object->pos[0] = source->pos[0];
        object->pos[1] = source->pos[1];
        object->pos[2] = source->pos[2];
        object->unk8 = source->unk8;
        object->progress = source->progress;
        object->sheet = gFxSheetData;
        object->image = gSharedFxAsset;
        object->palette = gFxSheetPalette;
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
