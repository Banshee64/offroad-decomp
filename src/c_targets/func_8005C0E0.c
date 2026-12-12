/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern s32 gSeqTableLoaded;

#define sTableLoaded gSeqTableLoaded

/* Memory needed to load `count` sequences starting with `firstId`. */
s32 SeqGetRangeLoadSize(s32 firstId, s32 count)
{
    s32 total = 0;
    s32 seqId;

    if (sTableLoaded != 0) {
        if (count == 0) {
            return 0;
        }
        seqId = firstId;
        while (count--) {
            total += SeqGetLoadSize(seqId);
            seqId++;
        }
    }
    return total;
}
