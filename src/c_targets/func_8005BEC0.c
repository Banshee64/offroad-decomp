/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern SeqPlayer *gSeqLoadPlayer;
extern s32 gSeqTableLoaded;

#define sPlayer gSeqLoadPlayer
#define sTableLoaded gSeqTableLoaded

/* Mark a sequence unloaded; returns 1 if it was loaded. */
s32 SeqUnload(s32 seqId)
{
    s32 result = 0;

    if (sTableLoaded != 0) {
        SeqEntry *entry;

        if (SeqIsValidId(seqId) == 0) {
            return 0;
        }
        entry = &sPlayer->bank->sequences[seqId];
        if (entry->tracks != 0) {
            entry->tracks = 0;
            result = 1;
        }
    }
    return result;
}

/* Memory needed to load a list of sequences, which ends with -1. */
s32 SeqGetListLoadSize(s16 *list)
{
    s32 total = 0;
    s16 *cursor;

    if (sTableLoaded != 0) {
        if (list[0] != -1) {
            cursor = list;
            do {
                total += SeqGetLoadSize(*cursor);
            } while (*++cursor != -1);
        }
    }
    return total;
}

/* Returns the bytes used. */
s32 SeqLoadList(s16 *list, u8 *dst)
{
    s32 total = 0;
    s16 *cursor;

    if (sTableLoaded != 0) {
        if (SeqFileOpen() == 0) {
            return 0;
        }
        if (list[0] != -1) {
            cursor = list;
            do {
                total += SeqLoad(*cursor, dst + total);
            } while (*++cursor != -1);
        }
        SeqFileClose();
    }
    return total;
}

s32 SeqUnloadList(s16 *list)
{
    s16 *cursor;
    s32 result = 0;

    if (sTableLoaded != 0) {
        if (list[0] != -1) {
            cursor = list;
            do {
                SeqUnload(*cursor);
                result = 1;
            } while (*++cursor != -1);
        }
    }
    return result;
}
