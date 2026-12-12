#include "offroad_types.h"

extern u16 *D_80085E14;
extern u32 __osDisableInt(void);
extern void __osRestoreInt(u32 mask);

/* osViBlack: update the next VI context while interrupts are disabled. */
void osViBlack(u8 active) {
    u32 mask = __osDisableInt();
    if (active)
        *D_80085E14 |= 0x20;
    else
        *D_80085E14 &= ~0x20;
    __osRestoreInt(mask);
}
