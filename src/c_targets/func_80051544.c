/* ido: 5.3 */
#include "offroad_sequencer.h"

extern s32 gSeqMemoryEnd;

/* End of the memory SeqOpen used. */
s32 SeqGetMemoryEnd(void)
{
    return gSeqMemoryEnd;
}
