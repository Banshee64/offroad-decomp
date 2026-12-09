/* kmc-flags: -g */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_types.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern u8 gLaunchedPieceTemplate[];
extern s32 gParticleTexels;
extern s32 gParticlePalette;
extern s32 D_8006E658;
extern u32 gObjFlagHasTask;
extern s32 *gSectionObjCounts;
extern u32 *ObjAlloc(u8 *);
extern void ObjAdd(u32 *);
extern u32 *TaskCreate(void (*callback)(void), u32 mask);
extern void ObjDropTask(void);

/* Allocate an object, copy position and fields from the current context's
   object, count it in gSectionObjCounts[slot] and attach a ObjDropTask task. */
u32 *ObjCloneCurrent(u8 *model, s32 slot)
{
    u32 *object = ObjAlloc(model);
    u32 *source = (u32 *)gCurrentTask[5];
    u32 *task;

    if (object != 0) {
        if (model == gLaunchedPieceTemplate) {
            object[23] = 0x60000290;
        }
        ((float *)object)[12] = ((float *)source)[12];
        ((float *)object)[13] = ((float *)source)[13];
        ((float *)object)[14] = ((float *)source)[14];
        object[2] = source[2];
        object[4] = source[4];
        object[8] = source[8];
        object[6] = source[6];
        object[17] = 0;
        object[16] = 0;
        object[15] = 0;
        object[18] = D_8006E658;
        object[19] = gParticleTexels;
        object[20] = gParticlePalette;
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
