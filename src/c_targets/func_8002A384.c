/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern u32 gObjFlagHasTask;
extern void TaskExit(void);

/* Place the context object at a fixed position and clear its active flags. */
void ObjPlaceFixedTask(void)
{
    u32 *object = (u32 *)gCurrentTask[5];
    float *position = (float *)object;

    position[12] = -37815.85f;
    position[13] = -53810.06f;
    position[14] = 249865.19f;
    object[22] = 0;
    object[5] &= ~gObjFlagHasTask;
    TaskExit();
}
