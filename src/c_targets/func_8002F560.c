/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern void TaskSetNext(u32 callback, s32 delay);
extern float RandSigned(void);
extern void ObjHoverRunWait(void);

void ObjHoverRunTask(void)
{
    gCurrentTask[6] = 0;
    gCurrentTask[8] = ((u8 *)gCurrentTask[5])[0x19];
    ((float *)gCurrentTask)[11] = (RandSigned() * 0.5f + 1.25f) * -46.933334f;
    gCurrentTask[9] = 0;
    gCurrentTask[10] = -1;
    gCurrentTask[7] = 0;
    TaskSetNext((u32)ObjHoverRunWait, 0);
}
