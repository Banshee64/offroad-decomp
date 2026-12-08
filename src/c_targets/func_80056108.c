/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern u8 gSeqPatchCmd[];

/* Run a control function on a track with a scratch command buffer. */
void SeqSendControl(SeqTrack *track, s32 value, void (*control)(SeqTrack *, s32))
{
    u8 *saved;

    saved = track->cmd;
    track->cmd = gSeqPatchCmd;
    control(track, value);
    track->cmd = saved;
}
