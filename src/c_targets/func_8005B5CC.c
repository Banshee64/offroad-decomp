/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern s32 gSeqNumSequences;

#define sNumSequences gSeqNumSequences

/* 1 if seqId is within the loaded sequence table. */
s32 SeqIsValidId(s32 seqId)
{
    if ((seqId < 0) || (seqId >= sNumSequences)) {
        return 0;
    }
    return 1;
}
