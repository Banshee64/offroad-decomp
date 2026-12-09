/* kmc-flags: -g */
#include "offroad_types.h"
extern void TaskExit(void);

/* Callback (address built in code) that only calls TaskExit. */
void func_8004C0D8(void)
{
    TaskExit();
}
