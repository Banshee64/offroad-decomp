#include "offroad_scheduler_matching.h"

extern void func_80061EC0(void);
extern void func_8005D880(void *);
extern void func_8005DA8C(void *);

void func_8004FE8C(void *task)
{
    func_80061EC0();
    func_8005D880(task);
    func_8005DA8C(task);
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
