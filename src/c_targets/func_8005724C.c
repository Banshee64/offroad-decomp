/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern s32 D_80084B38;
extern s32 D_8008B6C8;
extern void SeqRestoreInterrupts(s32);

#define sLockDepth D_80084B38
#define sSavedInterrupts D_8008B6C8

void SeqUnlock(void)
{
    if (--sLockDepth == 0) {
        SeqRestoreInterrupts(sSavedInterrupts);
    }
}
