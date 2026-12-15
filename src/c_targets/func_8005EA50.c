#include "offroad_scheduler_matching.h"
#include "offroad_os.h"

extern u8 D_800970E4;
extern u8 D_80102110;
extern void __osSiGetAccess(void);
extern void __osSiRelAccess(void);

/* Set the active controller channel count and invalidate the PIF command cache. */
s32 osContSetCh(u8 channels) {
    s32 result;

    result = 0;
    __osSiGetAccess();
    if (channels > 4) {
        D_800970E4 = 4;
    } else {
        D_800970E4 = channels;
    }
    D_80102110 = 0xfe;
    __osSiRelAccess();
    return result;
}
