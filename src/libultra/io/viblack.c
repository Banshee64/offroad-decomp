/* libultra: osViBlack. One retail object (viblack.o in the SDK archive). */
/* module: 0x8005E400 0x8005E460 */
#include "offroad_types.h"
#include "offroad_os.h"

extern u32 __osDisableInt(void);
extern void __osRestoreInt(u32 mask);

/* osViBlack: update the next VI context while interrupts are disabled. */
void osViBlack(u8 active) {
    u32 mask = __osDisableInt();
    if (active)
        __osViNext->state |= 0x20; /* VI_STATE_BLACK */
    else
        __osViNext->state &= ~0x20;
    __osRestoreInt(mask);
}
