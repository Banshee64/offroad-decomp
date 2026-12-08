/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern SeqInstance *SeqGetInstance(s32);

/* Longest elapsed time among the tracks of a playing handle. */
u32 SeqHandleGetTime(s32 handle)
{
    u32 longest = 0;
    SeqInstance *inst;
    s32 left;
    u8 *id;
    s32 m;
    u8 index;
    u32 time;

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
            index = *id++;
            if (index != SEQ_NO_TRACK) {
                SeqTrack *t = index + gSeqPlayer->tracks;

                left--;
                if (longest < t->time) {
                    longest = t->time;
                }
                if (left == 0) {
                    break;
                }
            }
        }
    }
    SeqUnlock();
    return longest;
}

void SeqTrackSetProgram(SeqTrack *t, s32 value)
{
    t->cmd[0] = SEQ_OP_PROGRAM;
    t->cmd[1] = value & 0xFF;
    t->cmd[2] = value >> 8;
    gSeqDrivers[t->driver][SEQ_OP_PROGRAM](t);
}

void SeqTrackSetPitchBend(SeqTrack *t, s32 value)
{
    t->cmd[0] = SEQ_OP_PITCH_BEND;
    t->cmd[1] = value & 0xFF;
    t->cmd[2] = value >> 8;
    gSeqDrivers[t->driver][SEQ_OP_PITCH_BEND](t);
}

void SeqTrackSetVolume(SeqTrack *t, s32 value)
{
    t->cmd[0] = SEQ_OP_VOLUME;
    t->cmd[1] = value;
    gSeqDrivers[t->driver][SEQ_OP_VOLUME](t);
}

void SeqTrackSetPan(SeqTrack *t, s32 value)
{
    t->cmd[0] = SEQ_OP_PAN;
    t->cmd[1] = value;
    gSeqDrivers[t->driver][SEQ_OP_PAN](t);
}
