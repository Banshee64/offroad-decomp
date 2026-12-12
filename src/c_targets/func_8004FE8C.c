/* kmc-flags: -g */
#include "offroad_types.h"

extern void osWritebackDCacheAll(void);
extern void osSpTaskLoad(void *);
extern void osSpTaskStartGo(void *);

void RspStartTask(void *task)
{
    osWritebackDCacheAll();
    osSpTaskLoad(task);
    osSpTaskStartGo(task);
}
