/* kmc-flags: -g */
#include "offroad_types.h"
extern void TaskExit(void);

/* Callback that only calls TaskExit (cf. func_8004C098..func_8004C0D8). */
void func_8004C0F8(void)
{
    TaskExit();
}
