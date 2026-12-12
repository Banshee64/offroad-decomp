/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern SeqPlayer *gSeqLoadPlayer;
extern s32 gSeqTableLoaded;

#define sPlayer gSeqLoadPlayer
#define sTableLoaded gSeqTableLoaded

/* Memory needed to load a sequence, or 0 if it is already loaded. */
s32 SeqGetLoadSize(s32 seqId)
{
    SeqEntry *entry;
    s32 result = 0;

    if (sTableLoaded != 0) {
        if (SeqIsValidId(seqId) == 0) {
            return 0;
        }
        entry = &sPlayer->bank->sequences[seqId];
        if (gSeqTracksPerInstance < entry->numTracks) {
            return 0;
        }
        if (entry->tracks == 0) {
            s32 size = entry->numTracks * (s32)sizeof(SeqTrackData);

            size += size & 1;
            size += size & 2;
            size += size & 4;
            result = entry->size + size;
        }
    }
    return result;
}
