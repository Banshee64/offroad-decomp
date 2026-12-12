/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern s32 gSeqNumSequences;

#define sNumSequences gSeqNumSequences

s32 SeqIsValidId(s32 seqId)
{
    if ((seqId < 0) || (seqId >= sNumSequences)) {
        return 0;
    }
    return 1;
}
