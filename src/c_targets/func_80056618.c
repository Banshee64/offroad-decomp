/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern u8 gSeqPatchCmd[];
extern SeqTrack *SeqGetTrack(s32, s32);
extern void SeqTrackSetPitchBend(SeqTrack *, s32);
extern void SeqTrackSetVolume(SeqTrack *, s32);
extern void SeqTrackSetPan(SeqTrack *, s32);
void SeqTrackNoteOff(SeqTrack *, s32);
void SeqTrackOp0A(SeqTrack *, s32);
void SeqTrackOp0B(SeqTrack *, s32);
void SeqTrackSetSustain(SeqTrack *, s32);
void SeqTrackSetReverb(SeqTrack *, s32);
void SeqTrackOp10(SeqTrack *, s32);
extern void SeqRequestTrackControl(s32, s32, s32, void (*)(SeqTrack *, s32));

/* Start a note on one track of a held handle. */
void SeqDoTrackNoteOn(s32 handle, s32 index, u8 key, u8 velocity)
{
    SeqTrack *track;
    u8 *saved;

    if (SeqIsOpen() != 0) {
        SeqLock();
        track = SeqGetTrack(handle, index);
        if (track != 0) {
            saved = track->cmd;
            track->cmd = gSeqPatchCmd;
            gSeqPatchCmd[0] = SEQ_OP_NOTE_ON;
            track->cmd[1] = key;
            track->cmd[2] = velocity;
            gSeqDrivers[track->driver][SEQ_OP_NOTE_ON](track);
            track->cmd = saved;
        }
        SeqUnlock();
    }
}

void SeqTrackNoteOff(SeqTrack *track, s32 value)
{
    track->cmd[0] = SEQ_OP_NOTE_OFF;
    track->cmd[1] = value;
    gSeqDrivers[track->driver][SEQ_OP_NOTE_OFF](track);
}

void SeqHandleNoteOff(s32 handle, s32 index, u8 value)
{
    SeqRequestTrackControl(handle, index, value, SeqTrackNoteOff);
}

void SeqHandleSetPitchBend(s32 handle, s32 index, s16 value)
{
    SeqRequestTrackControl(handle, index, value, SeqTrackSetPitchBend);
}

void SeqTrackOp0A(SeqTrack *track, s32 value)
{
    track->cmd[0] = SEQ_OP_0A;
    track->cmd[1] = value;
    gSeqDrivers[track->driver][SEQ_OP_0A](track);
}

void SeqHandleOp0A(s32 handle, s32 index, u8 value)
{
    SeqRequestTrackControl(handle, index, value, SeqTrackOp0A);
}

void SeqTrackOp0B(SeqTrack *track, s32 value)
{
    track->cmd[0] = SEQ_OP_0B;
    track->cmd[1] = value;
    gSeqDrivers[track->driver][SEQ_OP_0B](track);
}

void SeqHandleOp0B(s32 handle, s32 index, u8 value)
{
    SeqRequestTrackControl(handle, index, value, SeqTrackOp0B);
}

void SeqHandleSetVolume(s32 handle, s32 index, u8 value)
{
    SeqRequestTrackControl(handle, index, value, SeqTrackSetVolume);
}

void SeqHandleSetPan(s32 handle, s32 index, u8 value)
{
    SeqRequestTrackControl(handle, index, value, SeqTrackSetPan);
}

void SeqTrackSetSustain(SeqTrack *track, s32 value)
{
    track->cmd[0] = SEQ_OP_SUSTAIN;
    track->cmd[1] = value;
    gSeqDrivers[track->driver][SEQ_OP_SUSTAIN](track);
}

void SeqHandleSetSustain(s32 handle, s32 index, u8 value)
{
    SeqRequestTrackControl(handle, index, value, SeqTrackSetSustain);
}

void SeqTrackSetReverb(SeqTrack *track, s32 value)
{
    track->cmd[0] = SEQ_OP_REVERB;
    track->cmd[1] = value;
    gSeqDrivers[track->driver][SEQ_OP_REVERB](track);
}

void SeqHandleSetReverb(s32 handle, s32 index, u8 value)
{
    SeqRequestTrackControl(handle, index, value, SeqTrackSetReverb);
}

void SeqTrackOp10(SeqTrack *track, s32 value)
{
    track->cmd[0] = SEQ_OP_10;
    track->cmd[1] = value;
    gSeqDrivers[track->driver][SEQ_OP_10](track);
}

void SeqHandleOp10(s32 handle, s32 index, u8 value)
{
    SeqRequestTrackControl(handle, index, value, SeqTrackOp10);
}
