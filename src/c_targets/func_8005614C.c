/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern void SeqTrackSetProgram(SeqTrack *, s32);
extern void SeqTrackSetPitchBend(SeqTrack *, s32);
extern void SeqTrackSetVolume(SeqTrack *, s32);
extern void SeqTrackSetPan(SeqTrack *, s32);
extern void SeqSendControl(SeqTrack *, s32, void (*)(SeqTrack *, s32));

void SeqTrackSetParams(SeqTrack *t, SeqTrackParams *params)
{
    s32 flags;

    t->timed = 0;
    t->looped = 0;
    if (params == 0 || params->flags == 0) {
        return;
    }
    flags = params->flags;
    if (flags & SEQ_PARAM_VOLUME) {
        t->volume = params->volume;
        SeqSendControl(t, params->volume, SeqTrackSetVolume);
        if ((flags &= ~SEQ_PARAM_VOLUME) == 0) {
            return;
        }
    }
    if (flags & SEQ_PARAM_PAN) {
        t->pan = params->pan;
        SeqSendControl(t, params->pan, SeqTrackSetPan);
        if ((flags &= ~SEQ_PARAM_PAN) == 0) {
            return;
        }
    }
    if (flags & SEQ_PARAM_PROGRAM) {
        t->program = params->program;
        SeqSendControl(t, params->program, SeqTrackSetProgram);
        if ((flags &= ~SEQ_PARAM_PROGRAM) == 0) {
            return;
        }
    }
    if (flags & SEQ_PARAM_PITCH_BEND) {
        t->pitchBend = params->pitchBend;
        SeqSendControl(t, params->pitchBend, SeqTrackSetPitchBend);
        if ((flags &= ~SEQ_PARAM_PITCH_BEND) == 0) {
            return;
        }
    }
    if (flags & SEQ_PARAM_MUTE_GROUP) {
        if (t->muteGroups & (1 << params->muteGroup)) {
            t->muted = 1;
            gSeqDrivers[t->driver][SEQ_OP_SILENCE](t);
        } else {
            t->muted = 0;
        }
        if ((flags &= ~SEQ_PARAM_MUTE_GROUP) == 0) {
            return;
        }
    }
    if (flags & SEQ_PARAM_TEMPO) {
        t->tempo = params->tempo;
        t->tickRate = SeqCalcTickRate(SeqGetFrameRate(), t->ticksPerBeat, t->tempo);
        if ((flags &= ~SEQ_PARAM_TEMPO) == 0) {
            return;
        }
    }
    if (flags & SEQ_PARAM_DURATION) {
        t->endTime = t->time + params->duration;
        t->timed = 1;
        if ((flags &= ~SEQ_PARAM_DURATION) == 0) {
            return;
        }
    }
    if (flags & SEQ_PARAM_LOOP) {
        t->looped = 1;
    }
}
