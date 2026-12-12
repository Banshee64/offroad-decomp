/* kmc-flags: -g */
#include "offroad_types.h"
extern void TaskExit(void);

/* Callback that only calls TaskExit (cf. ObjBehaviorExitTask38..ObjBehaviorExitTask49). */
void ObjBehaviorExitTask48(void)
{
    TaskExit();
}
