/* kmc-flags: -g */
#include "offroad_types.h"

extern void func_80061EC0(void);
extern void func_8005D880(void *);
extern void func_8005DA8C(void *);

void RspStartTask(void *task)
{
    func_80061EC0();
    func_8005D880(task);
    func_8005DA8C(task);
}
