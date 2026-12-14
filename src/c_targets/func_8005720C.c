/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern s32 gSeqLockDepth;
extern s32 gSeqSavedInterrupts;
extern s32 SeqDisableInterrupts(s32 *);

#define sLockDepth gSeqLockDepth
#define sSavedInterrupts gSeqSavedInterrupts

/* Disable interrupts; calls nest. */
void SeqLock(void)
{
    s32 depth = sLockDepth;
    sLockDepth = depth + 1;
    if (depth == 0) {
        sSavedInterrupts = SeqDisableInterrupts(&sLockDepth);
    }
}
