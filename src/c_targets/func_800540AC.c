/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

/* Apply the params fields that params->flags selects to a running track;
 * volume, pan and pitch bend go to the driver as commands from a scratch
 * buffer. */
void SeqApplyParams(SeqTrack *track, SeqTrackParams *params)
{
    u8 *saved;
    s32 flags;
    u8 buf[4];
    s32 pad; /* stack padding: retail frame size */

    if (params != 0 && params->flags != 0) {
        flags = params->flags;
        if (flags & SEQ_PARAM_VOLUME) {
            saved = track->cmd;
            track->cmd = buf;
            buf[0] = SEQ_OP_VOLUME;
            track->cmd[1] = params->volume;
            gSeqDrivers[track->driver][SEQ_OP_VOLUME](track);
            track->cmd = saved;
        }
        if (flags & SEQ_PARAM_PAN) {
            saved = track->cmd;
            track->cmd = buf;
            buf[0] = SEQ_OP_PAN;
            track->cmd[1] = params->pan;
            gSeqDrivers[track->driver][SEQ_OP_PAN](track);
            track->cmd = saved;
        }
        if (flags & SEQ_PARAM_PROGRAM) {
            track->program = params->program;
        }
        if (flags & SEQ_PARAM_PITCH_BEND) {
            saved = track->cmd;
            track->cmd = buf;
            buf[0] = SEQ_OP_PITCH_BEND;
            track->cmd[1] = params->pitchBend & 0xFF;
            track->cmd[2] = (params->pitchBend >> 8) & 0xFF;
            gSeqDrivers[track->driver][SEQ_OP_PITCH_BEND](track);
            track->cmd = saved;
        }
        if (flags & SEQ_PARAM_MUTE_GROUP) {
            if (track->muteGroups & (1 << params->muteGroup)) {
                track->muted = 1;
            } else {
                track->muted = 0;
            }
        }
        if (flags & SEQ_PARAM_TEMPO) {
            track->tempo = params->tempo;
            track->tickRate = SeqCalcTickRate(SeqGetFrameRate(), track->ticksPerBeat, track->tempo);
        }
        if (flags & SEQ_PARAM_DURATION) {
            track->endTime = track->time + params->duration;
            track->timed = 1;
        }
        if (flags & SEQ_PARAM_LOOP) {
            track->looped = 1;
        }
    }
}
