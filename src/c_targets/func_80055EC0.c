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
    s32 slots;
    u8 index;
    u32 time;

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
            index = *id++;
            if (index != SEQ_NO_TRACK) {
                SeqTrack *track = index + gSeqPlayer->tracks;

                left--;
                if (longest < track->time) {
                    longest = track->time;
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

void SeqTrackSetProgram(SeqTrack *track, s32 value)
{
    track->cmd[0] = SEQ_OP_PROGRAM;
    track->cmd[1] = value & 0xFF;
    track->cmd[2] = value >> 8;
    gSeqDrivers[track->driver][SEQ_OP_PROGRAM](track);
}

void SeqTrackSetPitchBend(SeqTrack *track, s32 value)
{
    track->cmd[0] = SEQ_OP_PITCH_BEND;
    track->cmd[1] = value & 0xFF;
    track->cmd[2] = value >> 8;
    gSeqDrivers[track->driver][SEQ_OP_PITCH_BEND](track);
}

void SeqTrackSetVolume(SeqTrack *track, s32 value)
{
    track->cmd[0] = SEQ_OP_VOLUME;
    track->cmd[1] = value;
    gSeqDrivers[track->driver][SEQ_OP_VOLUME](track);
}

void SeqTrackSetPan(SeqTrack *track, s32 value)
{
    track->cmd[0] = SEQ_OP_PAN;
    track->cmd[1] = value;
    gSeqDrivers[track->driver][SEQ_OP_PAN](track);
}
