/* libultra: osViSetMode. One retail object (visetmode.o in the SDK archive). */
/* module: 0x8005DF00 0x8005DF50 */
#include "offroad_scheduler_matching.h"
#include "offroad_os.h"

extern u32 __osDisableInt(void);
extern void __osRestoreInt(u32 mask);

/* Install a VI mode and request that the manager apply it on the next retrace. */
void osViSetMode(OSViMode *mode) {
    u32 mask = __osDisableInt();
    __OSViContext *manager = __osViNext;
    manager->modep = mode;
    manager->state = 1;
    manager->control = manager->modep->comRegs.ctrl;
    __osRestoreInt(mask);
}
