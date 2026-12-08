/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

s32 SeqIsInitialized(void)
{
    if (gSeqInitialized == 0) {
        return 0;
    }
    return 1;
}
