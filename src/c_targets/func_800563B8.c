/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

/* Read a track's current settings back into a parameter block. */
void SeqTrackGetParams(SeqTrack *t, SeqTrackParams *params)
{
    s32 flags;

    if (params->flags == 0) {
        return;
    }
    flags = params->flags;
    if (flags & SEQ_PARAM_VOLUME) {
        params->volume = t->volume;
        if ((flags &= ~SEQ_PARAM_VOLUME) == 0) {
            return;
        }
    }
    if (flags & SEQ_PARAM_PAN) {
        params->pan = t->pan;
        if ((flags &= ~SEQ_PARAM_PAN) == 0) {
            return;
        }
    }
    if (flags & SEQ_PARAM_PROGRAM) {
        params->program = t->program;
        if ((flags &= ~SEQ_PARAM_PROGRAM) == 0) {
            return;
        }
    }
    if (flags & SEQ_PARAM_PITCH_BEND) {
        params->pitchBend = t->pitchBend;
        if ((flags &= ~SEQ_PARAM_PITCH_BEND) == 0) {
            return;
        }
    }
    if (flags & SEQ_PARAM_MUTE_GROUP) {
        params->muteGroup = t->muteGroups;
        if ((flags &= ~SEQ_PARAM_MUTE_GROUP) == 0) {
            return;
        }
    }
    if (flags & SEQ_PARAM_TEMPO) {
        params->tempo = t->tempo;
        if ((flags &= ~SEQ_PARAM_TEMPO) == 0) {
            return;
        }
    }
    if (flags & SEQ_PARAM_DURATION) {
        if (!t->timed) {
            params->flags &= ~SEQ_PARAM_DURATION;
        } else {
            params->duration = t->endTime - t->time;
        }
        if ((flags &= ~SEQ_PARAM_DURATION) == 0) {
            return;
        }
    }
    if (flags & SEQ_PARAM_LOOP) {
        if (!t->looped) {
            params->flags &= ~SEQ_PARAM_LOOP;
        }
    }
}
