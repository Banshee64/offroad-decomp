/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern void SeqDoTrackNoteOn(s32, s32, u8, u8);
extern void SeqTrackSetProgram(SeqTrack *, s32);
extern void SeqRequestTrackControl(s32, s32, s32, void (*)(SeqTrack *, s32));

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
