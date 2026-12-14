/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern void SeqTimerStop(void);

/* Stop the sequencer timer. */
void SeqStopTimer(void)
{
    SeqTimerStop();
}
