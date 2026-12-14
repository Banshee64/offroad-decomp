/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

/* 1 once SeqInit has run, 0 otherwise. */
s32 SeqIsInitialized(void)
{
    if (gSeqInitialized == 0) {
        return 0;
    }
    return 1;
}
