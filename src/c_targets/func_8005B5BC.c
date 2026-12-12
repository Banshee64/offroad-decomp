/* ido: 5.3 */
#include "offroad_sequencer.h"

extern s32 gSeqNumSequences;

#define sNumSequences gSeqNumSequences

s32 SeqGetNumSequences(void)
{
    return sNumSequences;
}
