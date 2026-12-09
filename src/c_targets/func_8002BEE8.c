/* kmc-flags: -g */
#include "offroad_sound.h"
typedef struct {
    u8 unk0[0x8];
    u32 unk8;
    u8 unkC[0x14 - 0xC];
    u32 flags;
    u8 unk18[0x30 - 0x18];
    float pos[3];
    u32 angle[3];
    u8 unk48[0x58 - 0x48];
    u32 task;
} Obj;

typedef struct {
    u8 unk0[0x4];
    u32 callback;
    u8 unk8[0x14 - 0x8];
    Obj *obj;
    float dist;
    u32 sound;
    u32 section;
} Ctx;

extern Ctx *gCurrentTask; /* current scheduler context */
extern u32 gObjFlagActive, gObjFlagHasTask;
extern SoundSlot *gSoundSlotsPtr;
extern float *gScratchMtx; /* 3x4 matrix */
extern s32 gFrameTicks;
extern void ObjFree(Obj *);
extern s32 ObjFindTagged(s32, s32);
extern void MtxEuler(u32 *, float *);
extern void TaskSetNext(u32 callback, s32 delay);

/* Scheduler task moving its object 273.8 units per tick along the third
   column of the matrix MtxEuler builds from the object's angle (into
   gScratchMtx), starting sound 138 unless sound slot 0 already plays 138.
   When the distance so far (dist) reaches 38400 and the object is not
   flagged in gObjFlagActive, it clears the gObjFlagHasTask flag, detaches
   and frees the object and stops the task. */
void ObjFlyStraightStep(void)
{
    float step;

    if (gCurrentTask->dist >= 38400.0f && !(gCurrentTask->obj->flags & gObjFlagActive)) {
        gCurrentTask->obj->flags &= ~gObjFlagHasTask;
        gCurrentTask->obj->task = 0;
        ObjFree(gCurrentTask->obj);
        TaskSetNext(gCurrentTask->callback, -1);
        return;
    }
    if ((s32)gCurrentTask->obj->unk8 >= 0) {
        gCurrentTask->obj->unk8 = ObjFindTagged(gCurrentTask->obj->unk8, gCurrentTask->section);
    }
    if (gCurrentTask->sound == 0 && gSoundSlotsPtr[0].id != 138) {
        gCurrentTask->sound = SoundPlayScaled(138, 192, 1.0f);
    }
    step = (float)gFrameTicks * 273.777771f;
    gCurrentTask->dist += step;
    MtxEuler(gCurrentTask->obj->angle, gScratchMtx);
    gCurrentTask->obj->pos[0] += gScratchMtx[2] * step;
    gCurrentTask->obj->pos[1] += gScratchMtx[6] * step;
    gCurrentTask->obj->pos[2] += gScratchMtx[10] * step;
    TaskSetNext(gCurrentTask->callback, 1);
}
