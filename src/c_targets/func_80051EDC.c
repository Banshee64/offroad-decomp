/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

/* Reset a track and take its settings from the song header, or from the
 * params fields that params->flags selects. */
void SeqInitTrack(SeqTrack *track, SeqTrackData *data, SeqTrackParams *params)
{
    s32 flags;

    track->active = 1;
    track->timed = 0;
    track->looped = 0;
    track->jumped = 0;
    track->noSustain = 1;
    track->soundClass = data->header->soundClass;
    track->driver = 1;
    track->numVoices = 0;
    track->ticksPerBeat = data->header->ticksPerBeat;
    track->tickFrac = 0;
    track->ticks = 0;
    track->time = 0;
    track->stack = track->stackBase;
    track->numLabels = data->header->numLabels;
    track->dataSize = data->header->dataSize;
    track->muteGroups = data->header->muteGroups;
    if (params == 0 || params->flags == 0) {
        flags = 0;
    } else {
        flags = params->flags;
    }
    if (flags & SEQ_PARAM_VOLUME) {
        track->volume = params->volume;
    } else {
        track->volume = data->header->volume;
    }
    if (flags & SEQ_PARAM_PAN) {
        track->pan = params->pan;
    } else {
        track->pan = data->header->pan;
    }
    if (flags & SEQ_PARAM_PROGRAM) {
        track->program = params->program;
    } else {
        track->program = data->header->program;
    }
    if (flags & SEQ_PARAM_PITCH_BEND) {
        track->pitchBend = params->pitchBend;
    } else {
        track->pitchBend = data->header->pitchBend;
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
        track->tempo = data->header->tempo;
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
        track->reverb = data->header->reverb;
    }
}
