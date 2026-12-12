/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern SeqPlayer *gSeqLoadPlayer;
extern s32 gSeqTableLoaded;
extern s32 SeqReadSequence(s32, u8 *);

#define sPlayer gSeqLoadPlayer
#define sTableLoaded gSeqTableLoaded

/* Load a sequence unless it is already loaded. Returns the bytes used. */
s32 SeqLoad(s32 seqId, u8 *dst)
{
    s32 result = 0;

    if (sTableLoaded != 0) {
        if (SeqIsValidId(seqId) == 0) {
            return 0;
        }
        if (sPlayer->bank->sequences[seqId].tracks == 0) {
            result = SeqReadSequence(seqId, dst);
        }
    }
    return result;
}
