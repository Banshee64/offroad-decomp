/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern s32 SeqStart(void *, s32, s32, s32, s32);
extern SeqInstance *SeqGetInstance(s32);

/* Track `index` of a held handle, or 0. */
SeqTrack *SeqGetTrack(s32 handle, s32 index)
{
    SeqInstance *inst;
    u8 id;
    SeqTrack *track;

    if (handle > 0 && (u32)handle <= gSeqMaxInstances) {
        inst = &gSeqPlayer->instances[(handle - 1) & 0xFF];
        if (inst->held) {
            id = inst->tracks[index];
            if (id != SEQ_NO_TRACK) {
                track = id + gSeqPlayer->tracks;
                if (track->held) {
                    return track;
                }
            }
        }
    }
    return 0;
}

s32 SeqOpenHandle(s32 seqId)
{
    if (SeqIsLoaded(seqId) == 0) {
        return 0;
    }
    return SeqStart(&gSeqPlayer->bank->sequences[seqId], seqId, 0, 1, 0);
}

/* 0: no such handle, 1: stopped, 2: playing. */
s32 SeqGetHandleState(s32 handle)
{
    SeqInstance *inst;
    s32 result;

    if (SeqIsOpen() == 0) {
        return 0;
    }
    result = 0;
    inst = SeqGetInstance(handle);
    if (inst != 0) {
        if (inst->state == SEQ_STATE_STOPPED) {
            result = 1;
        } else if (inst->state == SEQ_STATE_PLAYING) {
            result = 2;
        }
    }
    return result;
}

void SeqCloseHandle(s32 handle)
{
    SeqInstance *inst;
    s32 left;
    u8 *id;
    s32 slots;
    SeqTrack *track;

    if (SeqIsOpen() != 0) {
        SeqLock();
        inst = SeqGetInstance(handle);
        if (inst != 0) {
            left = inst->numTracks;
            slots = gSeqPlayer->tracksPerInstance;
            id = inst->tracks;
            while (slots--) {
                if (*id != SEQ_NO_TRACK) {
                    track = &gSeqPlayer->tracks[*id];
                    track->held = 0;
                    gSeqDrivers[track->driver][SEQ_OP_STOP](track);
                    if (--left == 0) {
                        break;
                    }
                }
                id++;
            }
            inst->held = 0;
        }
        SeqUnlock();
    }
}
