/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

/* 1 if seqId is a valid sequence of the open file and has track data. */
s32 SeqIsLoaded(s32 seqId)
{
    if (seqId < 0 || seqId >= SeqGetNumSequences()) {
        return 0;
    }
    if (gSeqPlayer->bank->sequences[seqId].tracks == 0) {
        return 0;
    }
    return 1;
}
