/* libultra: osViSetSpecialFeatures. One retail object (visetspecial.o in the SDK archive). */
/* module: 0x8005DF50 0x8005E0C0 */
#include "offroad_scheduler_matching.h"
#include "offroad_os.h"

extern u32 __osDisableInt(void);
extern void __osRestoreInt(u32 mask);

/* Apply requested VI control-register features and mark the context changed. */
void osViSetSpecialFeatures(u32 features) {
    u32 mask = __osDisableInt();

    if (features & 0x01) __osViNext->control |= 0x08;
    if (features & 0x02) __osViNext->control &= ~0x08;
    if (features & 0x04) __osViNext->control |= 0x04;
    if (features & 0x08) __osViNext->control &= ~0x04;
    if (features & 0x10) __osViNext->control |= 0x10;
    if (features & 0x20) __osViNext->control &= ~0x10;
    if (features & 0x40) {
        __osViNext->control |= 0x10000;
        __osViNext->control &= ~0x300;
    }
    if (features & 0x80) {
        __osViNext->control &= ~0x10000;
        __osViNext->control |= __osViNext->modep->comRegs.ctrl & 0x300;
    }
    __osViNext->state |= 0x08;
    __osRestoreInt(mask);
}
