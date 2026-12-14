/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern void SeqFreeMemory(void);
extern void SeqStopAll(void);

typedef void (*SeqPlayerFunc)(SeqPlayer *);

/* Close the open file: stop every sequence, run both drivers' exit hooks and
 * free the memory. */
void SeqClose(void)
{
    if (gSeqOpened != 0) {
        SeqStopAll();
        SeqDisableUpdates();
        ((SeqPlayerFunc)gSeqDrivers[0][SEQ_DRV_EXIT])(gSeqPlayer);
        ((SeqPlayerFunc)gSeqDrivers[1][SEQ_DRV_EXIT])(gSeqPlayer);
        SeqFreeMemory();
        gSeqOpened = 0;
    }
}
