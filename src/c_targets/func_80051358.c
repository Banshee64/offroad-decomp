/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

/* 1 while an instrument file is open (SeqOpen), 0 otherwise. */
s32 SeqIsOpen(void)
{
    if (gSeqOpened == 0) {
        return 0;
    }
    return 1;
}
