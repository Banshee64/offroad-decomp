/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

/* Start a sequence with a tag that SeqUpdateTag, SeqStopTag and
 * SeqGetTagState select it by. */
void SeqPlayTagged(s32 seqId, s32 tag)
{
    SeqStart(&gSeqPlayer->bank->sequences[seqId], seqId, tag, 0, 0);
}
