/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

void SeqInitTrack(SeqTrack *t, SeqTrackHeader **song, SeqTrackParams *params)
{
    s32 flags;

    t->active = 1;
    t->timed = 0;
    t->looped = 0;
    t->jumped = 0;
    t->noSustain = 1;
    t->soundClass = (*song)->soundClass;
    t->driver = 1;
    t->numVoices = 0;
    t->ticksPerBeat = (*song)->ticksPerBeat;
    t->tickFrac = 0;
    t->ticks = 0;
    t->time = 0;
    t->stack = t->stackBase;
    t->numLabels = (*song)->numLabels;
    t->dataSize = (*song)->dataSize;
    t->muteGroups = (*song)->muteGroups;
    if (params == 0 || params->flags == 0) {
        flags = 0;
    } else {
        flags = params->flags;
    }
    if (flags & SEQ_PARAM_VOLUME) {
        t->volume = params->volume;
    } else {
        t->volume = (*song)->volume;
    }
    if (flags & SEQ_PARAM_PAN) {
        t->pan = params->pan;
    } else {
        t->pan = (*song)->pan;
    }
    if (flags & SEQ_PARAM_PROGRAM) {
        t->program = params->program;
    } else {
        t->program = (*song)->program;
    }
    if (flags & SEQ_PARAM_PITCH_BEND) {
        t->pitchBend = params->pitchBend;
    } else {
        t->pitchBend = (*song)->pitchBend;
    }
    if (flags & SEQ_PARAM_MUTE_GROUP) {
        if (t->muteGroups & (1 << params->muteGroup)) {
            t->muted = 1;
        } else {
            t->muted = 0;
        }
    } else {
        t->muted = 0;
    }
    if (flags & SEQ_PARAM_TEMPO) {
        t->tempo = params->tempo;
    } else {
        t->tempo = (*song)->tempo;
    }
    t->tickRate = SeqCalcTickRate(SeqGetFrameRate(), t->ticksPerBeat, t->tempo);
    if (flags & SEQ_PARAM_DURATION) {
        t->endTime = t->time + params->duration;
        t->timed = 1;
    } else {
        t->timed = 0;
    }
    if (flags & SEQ_PARAM_LOOP) {
        t->looped = 1;
    } else {
        t->looped = 0;
    }
    if (flags & SEQ_PARAM_REVERB) {
        t->reverb = params->reverb;
    } else {
        t->reverb = (*song)->reverb;
    }
}
