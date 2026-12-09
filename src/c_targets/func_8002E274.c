/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern void TaskSetNext(u32 callback, s32 delay);
extern u8 *gTrackSections;
extern float AngleSinCosLerp(s32, float *);
extern void ObjSlideLoopReset(void);

void ObjSlideLoopFastTask(void)
{
    u32 *context = gCurrentTask;
    float *fcontext = (float *)context;
    s32 *entry;
    s32 base;
    s32 count;

    context[6] = ((u8 *)context[5])[0x19];
    base = ((signed char *)context[5])[0x18];
    context[7] = base;
    entry = *(s32 **)(gTrackSections + context[6] * 16 + 12);
    count = entry[16] - base - 1;
    context[8] = (u32)(entry + 17);
    context[7] = count;
    context[11] = ((u32 *)context[5])[2];
    fcontext[18] = 78.22222f;
    fcontext[17] = fcontext[18] * AngleSinCosLerp(((u32 *)context[5])[16], &fcontext[19]);
    fcontext[19] = fcontext[19] * fcontext[18];
    gCurrentTask[15] = 0xC800;
    ((float *)gCurrentTask)[16] = 11520.0f;
    TaskSetNext((u32)ObjSlideLoopReset, 0);
}
