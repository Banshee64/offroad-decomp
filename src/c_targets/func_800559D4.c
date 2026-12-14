/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern SeqInstance *SeqGetInstance(s32);
extern u32 SeqTrackAdvance(SeqTrack *, u32, u8 **);
extern u32 SeqHandleGetTime(s32);
extern u8 *SeqReadVarLen(u8 *, s32 *);

/* Rewind a track to its first command and run it forward to `end`
 * (same command walk as SeqTrackAdvance). */
u32 SeqTrackSeek(SeqTrack *track, u32 end, u8 **out)
{
    s32 pad[2]; /* stack padding: retail frame size */
    s32 delta;
    s32 done;
    u32 time;
    u8 *cmd;
    s32 op;

    delta = 0;
    time = 0;
    track->cmd = track->data;
    cmd = track->data;
    track->cmd = SeqReadVarLen(cmd, &delta);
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
                    track->jumped = 0;
                }
            } else {
                gSeqControlOps[SEQ_OP_SEQ_END - SEQ_OP_CALLBACK](track);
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

/* Advance every track of a playing handle by `offset` ticks; returns the
 * handle's longest track time. */
s32 SeqHandleAdvance(s32 handle, u32 offset)
{
    s32 pad[2]; /* stack padding: retail frame size */
    u8 *cmd;
    SeqInstance *inst;
    s32 left;
    u8 *id;
    s32 slots;
    SeqTrack *track;

    if (SeqIsOpen() == 0) {
        return 0;
    }
    SeqLock();
    inst = SeqGetInstance(handle);
    if (inst != 0) {
        left = inst->numTracks;
        slots = gSeqPlayer->tracksPerInstance;
        id = inst->tracks;
        while (slots--) {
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
    s32 slots;
    SeqTrack *track;

    if (SeqIsOpen() == 0) {
        return 0;
    }
    SeqLock();
    inst = SeqGetInstance(handle);
    if (inst != 0) {
        left = inst->numTracks;
        slots = gSeqPlayer->tracksPerInstance;
        id = inst->tracks;
        while (slots--) {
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
