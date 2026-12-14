/* ido: 5.3 */
#include "offroad_sequencer.h"

/* Let SeqTick run the queued commands and the tracks again. */
void SeqEnableUpdates(void)
{
    gSeqUpdatesEnabled = 1;
}
