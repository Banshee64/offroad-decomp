/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern SeqInstance *SeqGetInstance(s32);
extern u32 SeqTrackAdvance(SeqTrack *, u32, u8 **);
extern u32 SeqHandleGetTime(s32);
extern u8 *SeqReadVarLen(u8 *, s32 *);

/* Rewind a track to its first command and run it forward to `end`
 * (same command walk as SeqTrackAdvance). */
u32 SeqTrackSeek(SeqTrack *t, u32 end, u8 **out)
{
    s32 pad[2];
    s32 delta;
    s32 done;
    u32 time;
    u8 *cmd;
    s32 op;

    delta = 0;
    time = 0;
    t->cmd = t->data;
    cmd = t->data;
    t->cmd = SeqReadVarLen(cmd, &delta);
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
                    t->jumped = 0;
                }
            } else {
                gSeqControlOps[SEQ_OP_SEQ_END - SEQ_OP_CALLBACK](t);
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

/* Advance every track of a playing handle by `offset` ticks; returns the
 * handle's longest track time. */
s32 SeqHandleAdvance(s32 handle, u32 offset)
{
    s32 pad[2];
    u8 *cmd;
    SeqInstance *inst;
    s32 left;
    u8 *id;
    s32 m;
    SeqTrack *track;

    if (SeqIsOpen() == 0) {
        return 0;
    }
    SeqLock();
    inst = SeqGetInstance(handle);
    if (inst != 0) {
        left = inst->numTracks;
        m = gSeqPlayer->tracksPerInstance;
        id = inst->tracks;
        while (m--) {
            if (*id != SEQ_NO_TRACK) {
                track = &gSeqPlayer->tracks[*id];
                gSeqDrivers[track->driver][SEQ_OP_SILENCE](track);
                SeqTrackAdvance(track, track->time + offset, &cmd);
                if (--left == 0) {
                    break;
                }
            }
            id++;
        }
    }
    SeqUnlock();
    return SeqHandleGetTime(handle);
}

/* Seek every track of a playing handle to `time` from the start. */
s32 SeqHandleSeek(s32 handle, u32 time)
{
    SeqInstance *inst;
    s32 left;
    u8 *cmd;
    u8 *id;
    s32 m;
    SeqTrack *track;

    if (SeqIsOpen() == 0) {
        return 0;
    }
    SeqLock();
    inst = SeqGetInstance(handle);
    if (inst != 0) {
        left = inst->numTracks;
        m = gSeqPlayer->tracksPerInstance;
        id = inst->tracks;
        while (m--) {
            if (*id != SEQ_NO_TRACK) {
                track = &gSeqPlayer->tracks[*id];
                gSeqDrivers[track->driver][SEQ_OP_SILENCE](track);
                SeqTrackSeek(track, time, &cmd);
                if (--left == 0) {
                    break;
                }
            }
            id++;
        }
    }
    SeqUnlock();
    return SeqHandleGetTime(handle);
}
