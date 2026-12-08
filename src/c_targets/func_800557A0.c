/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern u8 *SeqReadVarLen(u8 *, s32 *);

/* Run a track's command stream forward from its current time to `end`:
 * driver commands (7-0x12) go to the track's driver, control commands
 * (0x13-0x23) to gSeqControlOps, 0x11/0x12 are skipped and 0x22 (end of track)
 * stops early. Each step reads the next delta with SeqReadVarLen.
 * Returns the track's new time; *out gets the last command reached. */
u32 SeqTrackAdvance(SeqTrack *t, u32 end, u8 **out)
{
    s32 pad[2];
    s32 delta;
    s32 done;
    u32 time;
    u8 *cmd;
    s32 op;

    time = t->time + (t->tickFrac >> 16);
    delta = t->delta;
    cmd = t->cmd;
    while (1) {
        time += delta;
        if (time >= end) {
            done = 1;
            break;
        }
        op = *t->cmd;
        if (op == SEQ_OP_TRACK_END) {
            done = 0;
            break;
        }
        if (op != SEQ_OP_NOTE_ON && op != SEQ_OP_NOTE_OFF) {
            if (op >= SEQ_OP_PROGRAM && op < SEQ_OP_CALLBACK) {
                gSeqDrivers[t->driver][op](t);
                t->cmd += gSeqOpLengths[op];
                cmd = t->cmd;
                t->cmd = SeqReadVarLen(t->cmd, &delta);
            } else if (op >= SEQ_OP_CALLBACK && op < SEQ_OP_END) {
                gSeqControlOps[op - SEQ_OP_CALLBACK](t);
                if (!t->jumped) {
                    t->cmd += gSeqOpLengths[op];
                    cmd = t->cmd;
                    t->cmd = SeqReadVarLen(t->cmd, &delta);
                } else {
                    cmd = t->cmd;
                    t->jumped = 0;
                }
            } else {
                gSeqControlOps[SEQ_OP_SEQ_END - SEQ_OP_CALLBACK](t);
                cmd = t->cmd;
            }
        } else {
            t->cmd += gSeqOpLengths[op];
            cmd = t->cmd;
            t->cmd = SeqReadVarLen(t->cmd, &delta);
        }
    }
    if (done) {
        t->delta = time - end;
        t->tickFrac = 0;
        t->time = end;
    } else {
        t->delta = 0;
        t->tickFrac = 0;
        t->time = time;
    }
    *out = cmd;
    return t->time;
}
