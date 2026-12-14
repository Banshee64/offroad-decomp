/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern s32 gSeqOwnsMemory;
extern s32 gSeqMemory;
extern void SeqFree(s32);

#define sOwnsMemory gSeqOwnsMemory
#define sMemory gSeqMemory

/* Free the sequencer memory if SeqOpen allocated it itself. */
void SeqFreeMemory(void)
{
    if (sOwnsMemory != 0) {
        if (sMemory != 0) {
            SeqFree(sMemory);
            sMemory = 0;
        }
        sOwnsMemory = 0;
    }
}
