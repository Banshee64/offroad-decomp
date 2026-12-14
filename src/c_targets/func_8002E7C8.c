/* kmc-flags: -g */
#include "offroad_racer.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern u32 gObjFlagHasTask;
extern s32 gFrameTicks;
extern s32 *gSectionObjCounts;
extern s32 gObjGroundNormalPtr;
extern s32 gCollHitCellIndex;
extern s32 gNumRacers;
extern Racer *gRacersByPlace[];
extern void ObjFree(u32 *);
extern float AngleSinCosLerp(s32, float *);
extern float CollGroundHeight(float, float, u32 *, s32, u32 *, u32 *);
extern s32 ObjFindTaggedInList(s32, s32, s32, s32);
extern void TaskSetNext(u32 callback, s32 delay);

#define CTX gCurrentTask
#define OBJ ((u32 *)gCurrentTask[5])
#define OBJF ((float *)gCurrentTask[5])

/* Scheduler task moving its object (context word 5) along its heading at
   62.58 units per tick (distance in context word 8) over the ground,
   easing its height towards the ground (a quarter of the gap when within
   160), keeping its cell counts and ground slot current; frees the object
   while its cell (context word 7) is below the last-place racer'yawSin
   section. */
void ObjMoveForwardStep(void)
{
    float speed = 62.5777779f;
    float *model = (float *)OBJ[21];
    float yawCos;
    float yawSin;
    float height;
    float y;

    CTX[8] = (s32)((float)(s32)CTX[8] + (float)gFrameTicks * speed);
    yawSin = AngleSinCosLerp(OBJ[16], &yawCos);
    OBJF[12] += yawSin * (float)gFrameTicks * speed;
    OBJF[14] += yawCos * (float)gFrameTicks * speed;
    if ((s32)CTX[7] < gRacersByPlace[gNumRacers - 1]->section - 1) {
        OBJ[5] &= ~gObjFlagHasTask;
        OBJ[22] = 0;
        ObjFree(OBJ);
        TaskSetNext(CTX[1], -1);
        return;
    }
    gSectionObjCounts[CTX[7]]--;
    y = CollGroundHeight(OBJF[12], OBJF[14], &CTX[7], gObjGroundNormalPtr, &CTX[9], &CTX[10]);
    if (y != 1.17549421e-38f) {
        height = OBJF[13];
        y = y - model[2] * 0.5f - height;
        if ((-160.0f < y) & (y < 160.0f)) {
            OBJF[13] = height + y * 0.25f;
        } else {
            OBJF[13] = height + y;
        }
        OBJ[2] = ObjFindTaggedInList(CTX[9], gCollHitCellIndex, CTX[7], OBJ[2]);
        OBJ[8] = ((u32 *)CTX[9])[2];
    }
    OBJ[6] &= 0xFF00FFFF;
    OBJ[6] |= CTX[7] << 16;
    gSectionObjCounts[CTX[7]]++;
    TaskSetNext(CTX[1], 1);
}
