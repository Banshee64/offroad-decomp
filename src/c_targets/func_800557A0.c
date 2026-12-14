/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern u8 *SeqReadVarLen(u8 *, s32 *);

/* Run a track's command stream forward from its current time to `end`:
 * driver commands (7-0x12) go to the track's driver, control commands
 * (0x13-0x23) to gSeqControlOps, 0x11/0x12 are skipped and 0x22 (end of track)
 * stops early. Each step reads the next delta with SeqReadVarLen.
 * Returns the track's new time; *out gets the last command reached. */
u32 SeqTrackAdvance(SeqTrack *track, u32 end, u8 **out)
{
    s32 pad[2]; /* stack padding: retail frame size */
    s32 delta;
    s32 done;
    u32 time;
    u8 *cmd;
    s32 op;

    time = track->time + (track->tickFrac >> 16);
    delta = track->delta;
    cmd = track->cmd;
    while (1) {
        time += delta;
        if (time >= end) {
            done = 1;
            break;
        }
        op = *track->cmd;
        if (op == SEQ_OP_TRACK_END) {
            done = 0;
            break;
        }
        if (op != SEQ_OP_NOTE_ON && op != SEQ_OP_NOTE_OFF) {
            if (op >= SEQ_OP_PROGRAM && op < SEQ_OP_CALLBACK) {
                gSeqDrivers[track->driver][op](track);
                track->cmd += gSeqOpLengths[op];
                cmd = track->cmd;
                track->cmd = SeqReadVarLen(track->cmd, &delta);
            } else if (op >= SEQ_OP_CALLBACK && op < SEQ_OP_END) {
                gSeqControlOps[op - SEQ_OP_CALLBACK](track);
                if (!track->jumped) {
                    track->cmd += gSeqOpLengths[op];
                    cmd = track->cmd;
                    track->cmd = SeqReadVarLen(track->cmd, &delta);
                } else {
                    cmd = track->cmd;
                    track->jumped = 0;
                }
            } else {
                gSeqControlOps[SEQ_OP_SEQ_END - SEQ_OP_CALLBACK](track);
                cmd = track->cmd;
            }
        } else {
            track->cmd += gSeqOpLengths[op];
            cmd = track->cmd;
            track->cmd = SeqReadVarLen(track->cmd, &delta);
        }
    }
    if (done) {
        track->delta = time - end;
        track->tickFrac = 0;
        track->time = end;
    } else {
        track->delta = 0;
        track->tickFrac = 0;
        track->time = time;
    }
    *out = cmd;
    return track->time;
}
