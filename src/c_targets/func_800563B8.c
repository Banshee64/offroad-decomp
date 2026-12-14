/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

/* Read a track's current settings back into a parameter block. */
void SeqTrackGetParams(SeqTrack *track, SeqTrackParams *params)
{
    s32 flags;

    if (params->flags == 0) {
        return;
    }
    flags = params->flags;
    if (flags & SEQ_PARAM_VOLUME) {
        params->volume = track->volume;
        if ((flags &= ~SEQ_PARAM_VOLUME) == 0) {
            return;
        }
    }
    if (flags & SEQ_PARAM_PAN) {
        params->pan = track->pan;
        if ((flags &= ~SEQ_PARAM_PAN) == 0) {
            return;
        }
    }
    if (flags & SEQ_PARAM_PROGRAM) {
        params->program = track->program;
        if ((flags &= ~SEQ_PARAM_PROGRAM) == 0) {
            return;
        }
    }
    if (flags & SEQ_PARAM_PITCH_BEND) {
        params->pitchBend = track->pitchBend;
        if ((flags &= ~SEQ_PARAM_PITCH_BEND) == 0) {
            return;
        }
    }
    if (flags & SEQ_PARAM_MUTE_GROUP) {
        params->muteGroup = track->muteGroups;
        if ((flags &= ~SEQ_PARAM_MUTE_GROUP) == 0) {
            return;
        }
    }
    if (flags & SEQ_PARAM_TEMPO) {
        params->tempo = track->tempo;
        if ((flags &= ~SEQ_PARAM_TEMPO) == 0) {
            return;
        }
    }
    if (flags & SEQ_PARAM_DURATION) {
        if (!track->timed) {
            params->flags &= ~SEQ_PARAM_DURATION;
        } else {
            params->duration = track->endTime - track->time;
        }
        if ((flags &= ~SEQ_PARAM_DURATION) == 0) {
            return;
        }
    }
    if (flags & SEQ_PARAM_LOOP) {
        if (!track->looped) {
            params->flags &= ~SEQ_PARAM_LOOP;
        }
    }
}
