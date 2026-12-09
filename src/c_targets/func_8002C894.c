/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern u8 gLaunchedPieceTemplate[];
extern s32 gFrameTicks;
extern u32 *ObjCloneCurrent(u8 *model, s32 slot);
extern float RandSignedA(void);
extern float AngleSinCosLerp(s32, float *);
extern void TaskSetNext(u32 callback, s32 delay);

/* Spawn a piece (model gLaunchedPieceTemplate) and give its task a random launch
   velocity (task floats 6..8) along context angle word 9, then move it one
   step. */
void ObjEmitLaunchedPiece(void)
{
    u32 *object = ObjCloneCurrent(gLaunchedPieceTemplate, gCurrentTask[6]);
    float *v;

    if (object != 0 && (v = (float *)object[22]) != 0) {
        float f = RandSignedA() /* launch speed, later reused for elapsed time */ * 23.466667f + 31.288889f;
        float s = AngleSinCosLerp(gCurrentTask[9], &v[6]);

        v[7] = s;
        v[8] = v[6] * -11.733334f - f * s;
        v[6] = v[7] * -11.733334f + f * v[6];
        v[7] = RandSignedA() * 26.400002f + 52.800003f;
        f = (float)gFrameTicks;
        ((float *)object)[12] += f * v[6];
        ((float *)object)[13] += f * v[7] + ((float *)object[21])[5] * 0.67f;
        ((float *)object)[14] += f * v[8];
    }
    TaskSetNext(gCurrentTask[1], 1);
}
