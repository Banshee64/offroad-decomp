/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

/* Stop and mute a running track; the instance stops with its last track. */
void SeqTrackPause(SeqTrack *track, SeqInstance *inst)
{
    if (!track->stopped) {
        track->muted = 1;
        track->stopped = 1;
        if (--inst->numPlaying == 0) {
            inst->state = SEQ_STATE_STOPPED;
        }
    }
}
