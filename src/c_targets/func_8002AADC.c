/* kmc-flags: -g */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_types.h"
extern u32 gObjFlagHasTask;
extern void ObjFree(u32 *);
extern void TaskExit(void);

/* Detach the object from its task (clear gObjFlagHasTask and the task link), free
   it and end the calling task. */
void ObjFreeAndExit(u32 *object)
{
    object[5] &= ~gObjFlagHasTask;
    object[22] = 0;
    ObjFree(object);
    TaskExit();
}
