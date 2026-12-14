/* kmc-flags: -g */
#include "offroad_types.h"

extern void TaskExit(void);

/* Task step that only exits; nothing refers to it. */
void func_80049B1C(void)
{
    TaskExit();
}
