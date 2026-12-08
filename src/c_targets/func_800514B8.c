/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern void SeqStopTimer(void);
extern void SeqClose(void);
extern void SeqSystemExit(void);

void SeqExit(s32 stopTimer)
{
    if (SeqIsInitialized() != 0) {
        if (gSeqInitialized != 0) {
            if (gSeqOpened != 0) {
                SeqClose();
            }
            SeqSystemExit();
            gSeqInitialized = 0;
            if ((stopTimer | gSeqTimerStarted) != 0) {
                SeqStopTimer();
            }
        }
    }
}
