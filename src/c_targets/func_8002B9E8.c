/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern float RandSignedA(void);
extern void TaskSetNext(u32 callback, s32 delay);
extern void ObjRiseDelay(void);

void ObjRiseReset(void)
{
    float t;

    ((float *)gCurrentTask[5])[13] = ((float *)(gCurrentTask[8] + gCurrentTask[7] * 0x24))[6];
    ((u32 *)gCurrentTask[5])[2] = 0;
    t = (RandSignedA() * 0.5f + 1.0f) * 31.288889f;
    gCurrentTask[10] = 1;
    ((float *)gCurrentTask)[9] = t;
    TaskSetNext((u32)ObjRiseDelay, 0);
}
