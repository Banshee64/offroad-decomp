/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

/* Reset a track and take its settings from the song header, or from the
 * params fields that params->flags selects. */
void SeqInitTrack(SeqTrack *track, SeqTrackHeader **song, SeqTrackParams *params)
{
    s32 flags;

    track->active = 1;
    track->timed = 0;
    track->looped = 0;
    track->jumped = 0;
    track->noSustain = 1;
    track->soundClass = (*song)->soundClass;
    track->driver = 1;
    track->numVoices = 0;
    track->ticksPerBeat = (*song)->ticksPerBeat;
    track->tickFrac = 0;
    track->ticks = 0;
    track->time = 0;
    track->stack = track->stackBase;
    track->numLabels = (*song)->numLabels;
    track->dataSize = (*song)->dataSize;
    track->muteGroups = (*song)->muteGroups;
    if (params == 0 || params->flags == 0) {
        flags = 0;
    } else {
        flags = params->flags;
    }
    if (flags & SEQ_PARAM_VOLUME) {
        track->volume = params->volume;
    } else {
        track->volume = (*song)->volume;
    }
    if (flags & SEQ_PARAM_PAN) {
        track->pan = params->pan;
    } else {
        track->pan = (*song)->pan;
    }
    if (flags & SEQ_PARAM_PROGRAM) {
        track->program = params->program;
    } else {
        track->program = (*song)->program;
    }
    if (flags & SEQ_PARAM_PITCH_BEND) {
        track->pitchBend = params->pitchBend;
    } else {
        track->pitchBend = (*song)->pitchBend;
    }
    if (flags & SEQ_PARAM_MUTE_GROUP) {
        if (track->muteGroups & (1 << params->muteGroup)) {
            track->muted = 1;
        } else {
            track->muted = 0;
        }
    } else {
        track->muted = 0;
    }
    if (flags & SEQ_PARAM_TEMPO) {
        track->tempo = params->tempo;
    } else {
        track->tempo = (*song)->tempo;
    }
    track->tickRate = SeqCalcTickRate(SeqGetFrameRate(), track->ticksPerBeat, track->tempo);
    if (flags & SEQ_PARAM_DURATION) {
        track->endTime = track->time + params->duration;
        track->timed = 1;
    } else {
        track->timed = 0;
    }
    if (flags & SEQ_PARAM_LOOP) {
        track->looped = 1;
    } else {
        track->looped = 0;
    }
    if (flags & SEQ_PARAM_REVERB) {
        track->reverb = params->reverb;
    } else {
        track->reverb = (*song)->reverb;
    }
}
