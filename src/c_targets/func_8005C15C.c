/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern s32 gSeqTableLoaded;
extern void SeqUnload(s32);

#define sTableLoaded gSeqTableLoaded

/* Returns the bytes used. */
s32 SeqLoadRange(s32 firstId, s32 count, u8 *dst)
{
    s32 total = 0;
    s32 seqId;

    if (sTableLoaded != 0) {
        if (SeqFileOpen() == 0) {
            return 0;
        }
        seqId = firstId;
        if (count == 0) {
            return 0;
        }
        while (count--) {
            total += SeqLoad(seqId, dst + total);
            seqId++;
        }
        SeqFileClose();
    }
    return total;
}

s32 SeqUnloadRange(s32 firstId, s32 count)
{
    s32 seqId;
    s32 result = 0;

    if (sTableLoaded != 0) {
        if (count == 0) {
            return 0;
        }
        seqId = firstId;
        while (count--) {
            result = 1;
            SeqUnload(seqId);
            seqId++;
        }
    }
    return result;
}
