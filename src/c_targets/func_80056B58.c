/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern SeqTrack *SeqGetTrack(s32, s32);
extern void SeqSendControl(SeqTrack *, s32, void (*)(SeqTrack *, s32));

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
