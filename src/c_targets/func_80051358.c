/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

s32 SeqIsOpen(void)
{
    if (gSeqOpened == 0) {
        return 0;
    }
    return 1;
}
