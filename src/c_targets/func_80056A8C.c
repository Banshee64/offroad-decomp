/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

typedef void (*SeqControlFunc)(SeqTrack *, s32);

extern void SeqDoTrackControl(s32, s32, s32, SeqControlFunc);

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
