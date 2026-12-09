/* kmc-flags: -g */
#include "offroad_types.h"
extern void TaskExit(void);

/* Callback wrapper (address stored as data) around TaskExit. */
void ObjExitImmediatelyTask(void)
{
    TaskExit();
}
