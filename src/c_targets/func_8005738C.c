/* ido: 5.3 */
#include "offroad_sequencer.h"

/* Mark the sequencer timer started (updates stay off until SeqEnableUpdates). */
void SeqTimerStart(void)
{
    gSeqUpdatesEnabled = 0;
    gSeqTimerStarted = 1;
}
