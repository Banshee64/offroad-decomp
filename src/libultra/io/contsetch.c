/* libultra: osContSetCh. One retail object (contsetch.o in the SDK archive). */
/* module: 0x8005EA50 0x8005EAB0 */
#include "offroad_scheduler_matching.h"
#include "offroad_os.h"

extern u8 __osMaxControllers;
extern u8 __osContLastCmd;
extern void __osSiGetAccess(void);
extern void __osSiRelAccess(void);

/* Set the active controller channel count and invalidate the PIF command cache. */
s32 osContSetCh(u8 channels) {
    s32 result;

    result = 0;
    __osSiGetAccess();
    if (channels > 4) {
        __osMaxControllers = 4;
    } else {
        __osMaxControllers = channels;
    }
    __osContLastCmd = 0xfe;
    __osSiRelAccess();
    return result;
}
