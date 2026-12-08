/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern s32 D_80084A80;
extern s32 D_80084A84;
extern void SeqFree(s32);

#define sOwnsMemory D_80084A80
#define sMemory D_80084A84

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
