/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern void SeqTrackResume(SeqTrack *, SeqInstance *);
extern SeqInstance *SeqGetInstance(s32);
extern SeqTrack *SeqGetTrack(s32, s32);
extern void SeqTrackSetParams(SeqTrack *, s32);
extern void SeqTrackGetParams(SeqTrack *, s32);
extern u8 *SeqReadVarLen(u8 *, s32 *);

void SeqHandlePlayTrackWithParams(s32 handle, s32 index, s32 arg2)
{
    SeqInstance *inst;
    SeqTrack *track;

    if (SeqIsOpen() != 0) {
        SeqLock();
        inst = SeqGetInstance(handle);
        if (inst != 0) {
            track = SeqGetTrack(handle, index);
            if (track != 0) {
                SeqTrackResume(track, inst);
                SeqTrackSetParams(track, arg2);
            }
        }
        SeqUnlock();
    }
}

void SeqHandlePlayTrack(s32 handle, s32 index)
{
    SeqHandlePlayTrackWithParams(handle, index, 0);
}

void SeqHandleGetParams(s32 handle, s32 arg1)
{
    SeqInstance *inst;
    s32 left;
    u8 *id;
    s32 m;

    if (SeqIsOpen() != 0) {
        SeqLock();
        inst = SeqGetInstance(handle);
        if (inst != 0) {
            left = inst->numTracks;
            m = gSeqPlayer->tracksPerInstance;
            id = inst->tracks;
            while (m--) {
                if (*id != SEQ_NO_TRACK) {
                    SeqTrackGetParams(&gSeqPlayer->tracks[*id], arg1);
                    if (--left == 0) {
                        break;
                    }
                }
                id++;
            }
        }
        SeqUnlock();
    }
}

void SeqHandleSetParams(s32 handle, s32 arg1)
{
    SeqInstance *inst;
    s32 left;
    u8 *id;
    s32 m;

    if (SeqIsOpen() != 0) {
        SeqLock();
        inst = SeqGetInstance(handle);
        if (inst != 0) {
            left = inst->numTracks;
            m = gSeqPlayer->tracksPerInstance;
            id = inst->tracks;
            while (m--) {
                if (*id != SEQ_NO_TRACK) {
                    SeqTrackSetParams(&gSeqPlayer->tracks[*id], arg1);
                    if (--left == 0) {
                        break;
                    }
                }
                id++;
            }
        }
        SeqUnlock();
    }
}

void SeqHandleStop(s32 handle)
{
    SeqInstance *inst;
    s32 left;
    u8 *id;
    s32 m;
    SeqTrack *track;

    if (SeqIsOpen() != 0) {
        SeqLock();
        inst = SeqGetInstance(handle);
        if (inst != 0) {
            left = inst->numTracks;
            m = gSeqPlayer->tracksPerInstance;
            id = inst->tracks;
            while (m--) {
                if (*id != SEQ_NO_TRACK) {
                    track = &gSeqPlayer->tracks[*id];
                    gSeqDrivers[track->driver][SEQ_OP_STOP](track);
                    if (--left == 0) {
                        break;
                    }
                }
                id++;
            }
        }
        SeqUnlock();
    }
}

void SeqHandleSetTempo(s32 handle, s16 value)
{
    s32 rate;
    SeqInstance *inst;
    s32 left;
    u8 *id;
    s32 m;
    SeqTrack *track;

    if (SeqIsOpen() != 0) {
        rate = 0;
        SeqLock();
        inst = SeqGetInstance(handle);
        if (inst != 0) {
            left = inst->numTracks;
            m = gSeqPlayer->tracksPerInstance;
            id = inst->tracks;
            while (m--) {
                if (*id != SEQ_NO_TRACK) {
                    track = &gSeqPlayer->tracks[*id];
                    track->tempo = value;
                    if (rate == 0) {
                        rate = SeqCalcTickRate(SeqGetFrameRate(), track->ticksPerBeat, track->tempo);
                    }
                    track->tickRate = rate;
                    if (--left == 0) {
                        break;
                    }
                }
                id++;
            }
        }
        SeqUnlock();
    }
}

void func_80055638(s32 arg0, s32 arg1, s32 arg2)
{
    SeqIsOpen();
}

s32 SeqHandleRewind(s32 handle)
{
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
                track->tickFrac = 0;
                track->time = 0;
                track->cmd = SeqReadVarLen(track->data, &track->delta);
                if (--left == 0) {
                    break;
                }
            }
            id++;
        }
    }
    SeqUnlock();
    return 0;
}
