#include "offroad_scheduler_matching.h"
extern void (*D_8008DF40)(void *, void *);
extern void *D_8008DF44;

void func_8005B570(void *argument)
{
    if (D_8008DF40 != 0) D_8008DF40(D_8008DF44, argument);
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
