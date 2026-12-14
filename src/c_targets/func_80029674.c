/* kmc-flags: -g */
#include "offroad_types.h"
extern s32 gObjDriftSpeed;
extern float RandSigned(void);
extern void TaskExit(void);

/* Pick this round's object drift speed: 96 * (1 +- 0.33 random), then exit. */
void ObjPickDriftSpeedTask(void)
{
    gObjDriftSpeed = (s32)((RandSigned() * 0.33f + 1.0f) * 96.0f);
    TaskExit();
}
