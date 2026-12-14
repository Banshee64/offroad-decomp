/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern void SeqTrackSetProgram(SeqTrack *, s32);
extern void SeqTrackSetPitchBend(SeqTrack *, s32);
extern void SeqTrackSetVolume(SeqTrack *, s32);
extern void SeqTrackSetPan(SeqTrack *, s32);
extern void SeqSendControl(SeqTrack *, s32, void (*)(SeqTrack *, s32));

/* Apply the params fields that params->flags selects to a track, sending
 * volume, pan, program and pitch bend through SeqSendControl; clears the
 * duration and loop state first. */
void SeqTrackSetParams(SeqTrack *track, SeqTrackParams *params)
{
    s32 flags;

    track->timed = 0;
    track->looped = 0;
    if (params == 0 || params->flags == 0) {
        return;
    }
    flags = params->flags;
    if (flags & SEQ_PARAM_VOLUME) {
        track->volume = params->volume;
        SeqSendControl(track, params->volume, SeqTrackSetVolume);
        if ((flags &= ~SEQ_PARAM_VOLUME) == 0) {
            return;
        }
    }
    if (flags & SEQ_PARAM_PAN) {
        track->pan = params->pan;
        SeqSendControl(track, params->pan, SeqTrackSetPan);
        if ((flags &= ~SEQ_PARAM_PAN) == 0) {
            return;
        }
    }
    if (flags & SEQ_PARAM_PROGRAM) {
        track->program = params->program;
        SeqSendControl(track, params->program, SeqTrackSetProgram);
        if ((flags &= ~SEQ_PARAM_PROGRAM) == 0) {
            return;
        }
    }
    if (flags & SEQ_PARAM_PITCH_BEND) {
        track->pitchBend = params->pitchBend;
        SeqSendControl(track, params->pitchBend, SeqTrackSetPitchBend);
        if ((flags &= ~SEQ_PARAM_PITCH_BEND) == 0) {
            return;
        }
    }
    if (flags & SEQ_PARAM_MUTE_GROUP) {
        if (track->muteGroups & (1 << params->muteGroup)) {
            track->muted = 1;
            gSeqDrivers[track->driver][SEQ_OP_SILENCE](track);
        } else {
            track->muted = 0;
        }
        if ((flags &= ~SEQ_PARAM_MUTE_GROUP) == 0) {
            return;
        }
    }
    if (flags & SEQ_PARAM_TEMPO) {
        track->tempo = params->tempo;
        track->tickRate = SeqCalcTickRate(SeqGetFrameRate(), track->ticksPerBeat, track->tempo);
        if ((flags &= ~SEQ_PARAM_TEMPO) == 0) {
            return;
        }
    }
    if (flags & SEQ_PARAM_DURATION) {
        track->endTime = track->time + params->duration;
        track->timed = 1;
        if ((flags &= ~SEQ_PARAM_DURATION) == 0) {
            return;
        }
    }
    if (flags & SEQ_PARAM_LOOP) {
        track->looped = 1;
    }
}
