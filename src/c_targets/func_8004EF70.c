/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
#include "offroad_os.h"
extern void osInitialize(void);
extern void IdleThread(void *);

/* Boot entry: osInitialize, then create and start the idle thread (thread 1). */
void BootMain(void)
{
    osInitialize();
    osCreateThread(&gIdleThread, 1, IdleThread, 0, &gMainThread, 0); /* the idle stack ends at gMainThread */
    osStartThread(&gIdleThread);
}
