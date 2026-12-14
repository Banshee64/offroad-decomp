/* ido: 5.3 */
#include "offroad_sequencer.h"

/* Stop SeqTick from running commands and tracks (SeqInit and SeqClose turn
 * updates off; SeqOpen turns them back on). */
void SeqDisableUpdates(void)
{
    gSeqUpdatesEnabled = 0;
}
