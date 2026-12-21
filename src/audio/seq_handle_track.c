/* Per-track handle commands: notes, pitch, volume, pan, sustain, reverb
 * (0x80056520-0x80056BD0).
 * One retail object: a pad word follows it. */
/* module: 0x80056520 0x80056BD0 */
/* ido: 5.3 */
#include "offroad_sequencer.h"

typedef void (*SeqControlFunc)(SeqTrack *, s32);

extern void SeqDoTrackNoteOn(s32, s32, u8, u8);
extern void SeqTrackSetProgram(SeqTrack *, s32);
extern void SeqRequestTrackControl(s32, s32, s32, void (*)(SeqTrack *, s32));
extern u8 gSeqPatchCmd[];
extern SeqTrack *SeqGetTrack(s32, s32);
extern void SeqTrackSetPitchBend(SeqTrack *, s32);
extern void SeqTrackSetVolume(SeqTrack *, s32);
extern void SeqTrackSetPan(SeqTrack *, s32);
extern void SeqDoTrackControl(s32, s32, s32, SeqControlFunc);
extern void SeqSendControl(SeqTrack *, s32, void (*)(SeqTrack *, s32));

/* Set the program of one track of a held handle (queued through
 * SeqRequestTrackControl). */
void SeqHandleSetProgram(s32 handle, s32 index, u16 program)
{
    SeqRequestTrackControl(handle, index, program, SeqTrackSetProgram);
}

void SeqHandleNoteOn(s32 handle, s32 index, u8 key, u8 velocity)
{
    SeqLock();
    SeqQueueCommand(SEQ_CMD_TRACK_NOTE_ON);
    SeqQueueArgs(&handle, 4);
    SeqQueueArgs(&index, 4);
    SeqQueueArgs(&key, 1);
    SeqQueueArgs(&velocity, 1);
    SeqUnlock();
}

void SeqRunTrackNoteOn(void)
{
    s32 handle;
    s32 index;
    u8 key;
    u8 velocity;

    SeqReadArgs(&handle, 4);
    SeqReadArgs(&index, 4);
    SeqReadArgs(&key, 1);
    SeqReadArgs(&velocity, 1);
    SeqDoTrackNoteOn(handle, index, key, velocity);
}

void SeqTrackNoteOff(SeqTrack *, s32);
void SeqTrackOp0A(SeqTrack *, s32);
void SeqTrackOp0B(SeqTrack *, s32);
void SeqTrackSetSustain(SeqTrack *, s32);
void SeqTrackSetReverb(SeqTrack *, s32);
void SeqTrackOp10(SeqTrack *, s32);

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

/* Queue a control function for track `index` of a handle. */
void SeqRequestTrackControl(s32 handle, s32 index, s32 value, SeqControlFunc control)
{
    SeqLock();
    SeqQueueCommand(SEQ_CMD_TRACK_CONTROL);
    SeqQueueArgs(&handle, 4);
    SeqQueueArgs(&index, 4);
    SeqQueueArgs(&value, 4);
    SeqQueueArgs(&control, 4);
    SeqUnlock();
}

void SeqRunTrackControl(void)
{
    s32 handle;
    s32 index;
    s32 value;
    SeqControlFunc control;

    SeqReadArgs(&handle, 4);
    SeqReadArgs(&index, 4);
    SeqReadArgs(&value, 4);
    SeqReadArgs(&control, 4);
    SeqDoTrackControl(handle, index, value, control);
}

/* Run a control function on track index of a held handle (SeqRunTrackControl
 * queue entry). */
void SeqDoTrackControl(s32 handle, s32 index, s32 value, void (*control)(SeqTrack *, s32))
{
    SeqTrack *track;

    if (SeqIsOpen() != 0) {
        SeqLock();
        track = SeqGetTrack(handle, index);
        if (track != 0) {
            SeqSendControl(track, value, control);
        }
        SeqUnlock();
    }
}
