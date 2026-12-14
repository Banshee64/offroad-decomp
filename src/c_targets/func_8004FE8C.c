/* kmc-flags: -g */
#include "offroad_types.h"

extern void osWritebackDCacheAll(void);
extern void osSpTaskLoad(void *);
extern void osSpTaskStartGo(void *);

/* Write back the data cache, then load and start an RSP task. */
void RspStartTask(void *task)
{
    osWritebackDCacheAll();
    osSpTaskLoad(task);
    osSpTaskStartGo(task);
}
