/* kmc-flags: -g */
#include "offroad_sound.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern u32 gObjFlagActive, gObjFlagHasTask;
extern float *gScratchMtx; /* 3x4 matrix */
extern s32 gFrameTicks;
extern void ObjFree(u32 *);
extern s32 ObjFindTagged(s32, s32);
extern void MtxEuler(u32 *, float *);
extern s32 MathAngleFromFloat(float *);
extern void TaskSetNext(u32 callback, s32 delay);

#define CTX gCurrentTask
#define CTXF ((float *)gCurrentTask)
#define OBJ ((u32 *)gCurrentTask[5])
#define OBJF ((float *)gCurrentTask[5])

/* Scheduler task flying its object (context word 5) along its matrix's
   third column at 312.9 units per tick (distance in context float 6):
   from 9600 it starts banking (word 17, sound 141 once), from 19200 it
   pitches up (word 15, capped at 60 degrees) and levels the bank; after
   38400 it is freed unless flagged in gObjFlagActive. */
void ObjFlyClimbStep(void)
{
    float f;

    if (CTXF[6] >= 38400.0f && !(OBJ[5] & gObjFlagActive)) {
        OBJ[5] &= ~gObjFlagHasTask;
        OBJ[22] = 0;
        ObjFree(OBJ);
        TaskSetNext(CTX[1], -1);
        return;
    }
    if ((s32)OBJ[2] >= 0) {
        OBJ[2] = ObjFindTagged(OBJ[2], CTX[8]);
    }
    f = (float)gFrameTicks * 312.888885f;
    CTXF[6] += f;
    MtxEuler(OBJ + 15, gScratchMtx);
    OBJF[12] += gScratchMtx[2] * f;
    OBJF[13] += gScratchMtx[6] * f;
    OBJF[14] += gScratchMtx[10] * f;
    if (CTXF[6] >= 19200.0f) {
        f = (float)gFrameTicks * 11930465.0f;
        f = f + (float)(s32)OBJ[15];
        if (f > 715827904.0f) {
            f = 715827904.0f;
        }
        OBJ[15] = (s32)f;
        f = (float)gFrameTicks * 71582792.0f;
        f = f + (float)(s32)OBJ[17];
        if (((s32)OBJ[17] < 0) & (f > 0.0f)) {
            f = 0.0f;
        }
        OBJ[17] = MathAngleFromFloat(&f);
    } else if (CTXF[6] >= 9600.0f) {
        f = (float)gFrameTicks * 71582792.0f;
        OBJ[17] += MathAngleFromFloat(&f);
        if (CTX[7] == 0) {
            CTX[7] = SoundPlayInOwnSlot(141);
        }
    }
    TaskSetNext(CTX[1], 1);
}
