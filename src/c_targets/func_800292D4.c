/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern float RandSigned(void);
extern s32 RandRange(s32);
extern void ObjMoveStraight(u32, u32 *);

/* Straight-mover task: start distance 32000 + random 0..2400, speed 22 +- 10%,
   then ObjMoveStraight. */
void ObjMoveStraightTask(void)
{
    u32 *context = gCurrentTask;
    u32 object = context[5];

    context[6] = (s32)((float)RandRange(0x960) + 32000.0f);
    context[11] = (s32)((RandSigned() * 0.1f + 1.0f) * 22.0f);
    ObjMoveStraight(object, context);
}
