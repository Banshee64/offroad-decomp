/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

void SeqApplyParams(SeqTrack *t, SeqTrackParams *params)
{
    u8 *saved;
    s32 flags;
    u8 buf[4];
    s32 pad;

    if (params != 0 && params->flags != 0) {
        flags = params->flags;
        if (flags & SEQ_PARAM_VOLUME) {
            saved = t->cmd;
            t->cmd = buf;
            buf[0] = SEQ_OP_VOLUME;
            t->cmd[1] = params->volume;
            gSeqDrivers[t->driver][SEQ_OP_VOLUME](t);
            t->cmd = saved;
        }
        if (flags & SEQ_PARAM_PAN) {
            saved = t->cmd;
            t->cmd = buf;
            buf[0] = SEQ_OP_PAN;
            t->cmd[1] = params->pan;
            gSeqDrivers[t->driver][SEQ_OP_PAN](t);
            t->cmd = saved;
        }
        if (flags & SEQ_PARAM_PROGRAM) {
            t->program = params->program;
        }
        if (flags & SEQ_PARAM_PITCH_BEND) {
            saved = t->cmd;
            t->cmd = buf;
            buf[0] = SEQ_OP_PITCH_BEND;
            t->cmd[1] = params->pitchBend & 0xFF;
            t->cmd[2] = (params->pitchBend >> 8) & 0xFF;
            gSeqDrivers[t->driver][SEQ_OP_PITCH_BEND](t);
            t->cmd = saved;
        }
        if (flags & SEQ_PARAM_MUTE_GROUP) {
            if (t->muteGroups & (1 << params->muteGroup)) {
                t->muted = 1;
            } else {
                t->muted = 0;
            }
        }
        if (flags & SEQ_PARAM_TEMPO) {
            t->tempo = params->tempo;
            t->tickRate = SeqCalcTickRate(SeqGetFrameRate(), t->ticksPerBeat, t->tempo);
        }
        if (flags & SEQ_PARAM_DURATION) {
            t->endTime = t->time + params->duration;
            t->timed = 1;
        }
        if (flags & SEQ_PARAM_LOOP) {
            t->looped = 1;
        }
    }
}
