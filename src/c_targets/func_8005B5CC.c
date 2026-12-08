/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern s32 D_8008DF38;

#define sNumSequences D_8008DF38

s32 SeqIsValidId(s32 seqId)
{
    if ((seqId < 0) || (seqId >= sNumSequences)) {
        return 0;
    }
    return 1;
}
