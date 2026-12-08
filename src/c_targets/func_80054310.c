/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern void SeqDoUpdateTag(s32, SeqTrackParams *);

/* Change the settings of every track started with `tag`. */
void SeqUpdateTag(s32 tag, SeqTrackParams *params)
{
    SeqLock();
    SeqQueueCommand(SEQ_CMD_UPDATE_TAG);
    SeqQueueArgs(&tag, 4);
    SeqQueueArgs(params, sizeof(SeqTrackParams));
    SeqUnlock();
}

void SeqRunUpdateTag(void)
{
    s32 tag;
    SeqTrackParams params;

    SeqReadArgs(&tag, 4);
    SeqReadArgs(&params, sizeof(SeqTrackParams));
    SeqDoUpdateTag(tag, &params);
}
