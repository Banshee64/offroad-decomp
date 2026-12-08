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
    SeqTrack *t;
    u8 *saved;

    if (SeqIsOpen() != 0) {
        SeqLock();
        t = SeqGetTrack(handle, index);
        if (t != 0) {
            saved = t->cmd;
            t->cmd = gSeqPatchCmd;
            gSeqPatchCmd[0] = SEQ_OP_NOTE_ON;
            t->cmd[1] = key;
            t->cmd[2] = velocity;
            gSeqDrivers[t->driver][SEQ_OP_NOTE_ON](t);
            t->cmd = saved;
        }
        SeqUnlock();
    }
}

void SeqTrackNoteOff(SeqTrack *t, s32 value)
{
    t->cmd[0] = SEQ_OP_NOTE_OFF;
    t->cmd[1] = value;
    gSeqDrivers[t->driver][SEQ_OP_NOTE_OFF](t);
}

void SeqHandleNoteOff(s32 arg0, s32 arg1, u8 value)
{
    SeqRequestTrackControl(arg0, arg1, value, SeqTrackNoteOff);
}

void SeqHandleSetPitchBend(s32 arg0, s32 arg1, s16 value)
{
    SeqRequestTrackControl(arg0, arg1, value, SeqTrackSetPitchBend);
}

void SeqTrackOp0A(SeqTrack *t, s32 value)
{
    t->cmd[0] = SEQ_OP_0A;
    t->cmd[1] = value;
    gSeqDrivers[t->driver][SEQ_OP_0A](t);
}

void SeqHandleOp0A(s32 arg0, s32 arg1, u8 value)
{
    SeqRequestTrackControl(arg0, arg1, value, SeqTrackOp0A);
}

void SeqTrackOp0B(SeqTrack *t, s32 value)
{
    t->cmd[0] = SEQ_OP_0B;
    t->cmd[1] = value;
    gSeqDrivers[t->driver][SEQ_OP_0B](t);
}

void SeqHandleOp0B(s32 arg0, s32 arg1, u8 value)
{
    SeqRequestTrackControl(arg0, arg1, value, SeqTrackOp0B);
}

void SeqHandleSetVolume(s32 arg0, s32 arg1, u8 value)
{
    SeqRequestTrackControl(arg0, arg1, value, SeqTrackSetVolume);
}

void SeqHandleSetPan(s32 arg0, s32 arg1, u8 value)
{
    SeqRequestTrackControl(arg0, arg1, value, SeqTrackSetPan);
}

void SeqTrackSetSustain(SeqTrack *t, s32 value)
{
    t->cmd[0] = SEQ_OP_SUSTAIN;
    t->cmd[1] = value;
    gSeqDrivers[t->driver][SEQ_OP_SUSTAIN](t);
}

void SeqHandleSetSustain(s32 arg0, s32 arg1, u8 value)
{
    SeqRequestTrackControl(arg0, arg1, value, SeqTrackSetSustain);
}

void SeqTrackSetReverb(SeqTrack *t, s32 value)
{
    t->cmd[0] = SEQ_OP_REVERB;
    t->cmd[1] = value;
    gSeqDrivers[t->driver][SEQ_OP_REVERB](t);
}

void SeqHandleSetReverb(s32 arg0, s32 arg1, u8 value)
{
    SeqRequestTrackControl(arg0, arg1, value, SeqTrackSetReverb);
}

void SeqTrackOp10(SeqTrack *t, s32 value)
{
    t->cmd[0] = SEQ_OP_10;
    t->cmd[1] = value;
    gSeqDrivers[t->driver][SEQ_OP_10](t);
}

void SeqHandleOp10(s32 arg0, s32 arg1, u8 value)
{
    SeqRequestTrackControl(arg0, arg1, value, SeqTrackOp10);
}
