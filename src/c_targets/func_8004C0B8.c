/* kmc-flags: -g */
#include "offroad_types.h"
extern void TaskExit(void);

/* Callback (address built in code) that only calls TaskExit. */
void func_8004C0B8(void)
{
    TaskExit();
}
