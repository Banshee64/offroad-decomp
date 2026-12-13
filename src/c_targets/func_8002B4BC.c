/* kmc-flags: -g */
#include "offroad_racer.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern u32 gObjFlagHasTask;
extern float *gScratchMtx; /* 3x4 matrix */
extern s32 gFrameTicks;
extern s32 *gSectionObjCounts;
extern s32 gObjGroundNormalPtr;
extern s32 gCollHitCellIndex;
extern s32 gNumRacers;
extern Racer *gRacersByPlace[];
extern void ObjFree(u32 *);
extern void MtxEuler(u32 *, float *);
extern float CollGroundHeight(float, float, u32 *, s32, u32 *, u32 *);
extern s32 ObjFindTaggedInList(s32, s32, s32, s32);
extern s32 CameraProgressDelta(u32);
extern void ObjFlySoundTask(void);
extern u32 *TaskCreate(void (*)(void), u32);
extern void TaskSetNext(u32 callback, s32 delay);

#define CTX gCurrentTask
#define CTXF ((float *)gCurrentTask)
#define OBJ ((u32 *)gCurrentTask[5])
#define OBJF ((float *)gCurrentTask[5])

/* Scheduler task for a climbing, banking object (context word 5): moves
   it along its matrix's third column at context float 11 per tick over
   the ground, pitches it up (word 15) and turns/banks it (words 16, 17)
   by fixed steps per tick, and starts task ObjFlySoundTask once
   CameraProgressDelta reports it within 19200. Frees the object while its cell
   (context word 7) is below the last-place racer's section. */
void ObjFlyPathExit(void)
{
    s32 i;

    if ((s32)CTX[7] < gRacersByPlace[gNumRacers - 1]->section - 1) {
        OBJ[5] &= ~gObjFlagHasTask;
        OBJ[22] = 0;
        ObjFree(OBJ);
        TaskSetNext(CTX[1], -1);
        return;
    }
    MtxEuler(OBJ + 15, gScratchMtx);
    OBJF[12] += gScratchMtx[2] * (float)gFrameTicks * CTXF[11];
    OBJF[13] += gScratchMtx[6] * (float)gFrameTicks * CTXF[11];
    OBJF[14] += gScratchMtx[10] * (float)gFrameTicks * CTXF[11];
    gSectionObjCounts[CTX[7]]--;
    if (CollGroundHeight(OBJF[12], OBJF[14], &CTX[7], gObjGroundNormalPtr, &CTX[10], &CTX[13]) != 1.17549421e-38f) {
        OBJ[2] = ObjFindTaggedInList(CTX[10], gCollHitCellIndex, CTX[7], OBJ[2]);
        OBJ[8] = ((u32 *)CTX[10])[2];
    }
    for (i = 0; i < gFrameTicks; i++) {
        if ((s32)OBJ[15] > 0x1555555D) {
            OBJ[15] = 0x1555555E;
        } else {
            OBJ[15] += 0x5B05B0;
        }
        if ((s32)CTX[9] <= 0x1555555D) {
            CTX[9] += 0x5B05B0;
            OBJ[16] += 0x5B05B0;
            if (!((s32)OBJ[17] > 0x1C71C727)) {
                OBJ[17] += 0xB60B61;
            }
        } else if ((s32)OBJ[17] > 0) {
            OBJ[17] += -0xB60B61;
        } else {
            OBJ[17] = 0;
        }
    }
    if (CTX[12] == 0 && CameraProgressDelta(OBJ[8]) < 19200) {
        CTX[12] = 1;
        TaskCreate(ObjFlySoundTask, 10240);
    }
    OBJ[6] &= 0xFF00FFFF;
    OBJ[6] |= CTX[7] << 16;
    gSectionObjCounts[CTX[7]]++;
    TaskSetNext(CTX[1], 1);
}
