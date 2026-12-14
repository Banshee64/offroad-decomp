/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern s32 gSeqLockDepth;
extern s32 gSeqSavedInterrupts;
extern void SeqRestoreInterrupts(s32);

#define sLockDepth gSeqLockDepth
#define sSavedInterrupts gSeqSavedInterrupts

/* Leave a SeqLock section; the outermost unlock restores the saved
 * interrupts. */
void SeqUnlock(void)
{
    if (--sLockDepth == 0) {
        SeqRestoreInterrupts(sSavedInterrupts);
    }
}
