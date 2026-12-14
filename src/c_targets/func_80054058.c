/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern s32 SeqStart(SeqEntry *, s32, s32, s32, SeqTrackParams *);

/* Start a tagged sequence with track settings from params. */
void SeqPlayTaggedWithParams(s32 seqId, s32 tag, SeqTrackParams *params)
{
    SeqStart(&gSeqPlayer->bank->sequences[seqId], seqId, tag, 0, params);
}
