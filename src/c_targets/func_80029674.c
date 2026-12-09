/* kmc-flags: -g */
#include "offroad_types.h"
extern s32 gObjDriftSpeed;
extern float RandSigned(void);
extern void TaskExit(void);

void ObjPickDriftSpeedTask(void)
{
    gObjDriftSpeed = (s32)((RandSigned() * 0.33f + 1.0f) * 96.0f);
    TaskExit();
}
