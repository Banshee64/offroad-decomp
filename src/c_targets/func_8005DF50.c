#include "offroad_scheduler_matching.h"
#include "offroad_os.h"

extern __OSViContext *D_80085E14; /* __osViNext */
extern u32 __osDisableInt(void);
extern void __osRestoreInt(u32 mask);

/* Apply requested VI control-register features and mark the context changed. */
void osViSetSpecialFeatures(u32 features) {
    u32 mask = __osDisableInt();

    if (features & 0x01) D_80085E14->control |= 0x08;
    if (features & 0x02) D_80085E14->control &= ~0x08;
    if (features & 0x04) D_80085E14->control |= 0x04;
    if (features & 0x08) D_80085E14->control &= ~0x04;
    if (features & 0x10) D_80085E14->control |= 0x10;
    if (features & 0x20) D_80085E14->control &= ~0x10;
    if (features & 0x40) {
        D_80085E14->control |= 0x10000;
        D_80085E14->control &= ~0x300;
    }
    if (features & 0x80) {
        D_80085E14->control &= ~0x10000;
        D_80085E14->control |= D_80085E14->modep->comRegs.ctrl & 0x300;
    }
    D_80085E14->state |= 0x08;
    __osRestoreInt(mask);
}
