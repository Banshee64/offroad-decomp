/* kmc-flags: -g */
#include "offroad_types.h"
extern void TaskExit(void);

/* Callback (address built in code) that only calls TaskExit. */
void ObjBehaviorExitTask49(void)
{
    TaskExit();
}
