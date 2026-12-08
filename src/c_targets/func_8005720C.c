/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern s32 D_80084B38;
extern s32 D_8008B6C8;
extern s32 SeqDisableInterrupts(s32 *);

#define sLockDepth D_80084B38
#define sSavedInterrupts D_8008B6C8

/* Disable interrupts; calls nest. */
void SeqLock(void)
{
    s32 old = sLockDepth;
    sLockDepth = old + 1;
    if (old == 0) {
        sSavedInterrupts = SeqDisableInterrupts(&sLockDepth);
    }
}
