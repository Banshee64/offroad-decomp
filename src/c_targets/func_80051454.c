/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern void SeqStartTimer(void);
extern void SeqSystemInit(void);

/* Returns 1 if the sequencer was not initialized yet. */
s32 SeqInit(void)
{
    s32 result;

    result = 0;
    if (gSeqInitialized == 0) {
        SeqDisableUpdates();
        if (gSeqTimerStarted == 0) {
            SeqStartTimer();
        }
        SeqSystemInit();
        gSeqInitialized = 1;
        result = 1;
    }
    return result;
}
