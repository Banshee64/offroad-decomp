/* ido: 5.3 */
#include "offroad_sequencer.h"

/* The current sequence player (set up by SeqOpen). */
SeqPlayer *SeqGetPlayer(void)
{
    return gSeqPlayer;
}
