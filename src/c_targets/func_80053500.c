/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

/* Let a stopped track run and count it in its instance. */
void SeqTrackResume(SeqTrack *track, SeqInstance *inst)
{
    if (track->stopped) {
        track->muted = 0;
        track->stopped = 0;
        if (++inst->numPlaying != 0) {
            inst->state = SEQ_STATE_PLAYING;
        }
    }
}
