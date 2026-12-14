/* ido: 5.3 */
#include "offroad_sequencer.h"

extern s32 gSeqNumSequences;

#define sNumSequences gSeqNumSequences

/* Number of sequences in the SSEQ table loaded by SeqLoadTable. */
s32 SeqGetNumSequences(void)
{
    return sNumSequences;
}
