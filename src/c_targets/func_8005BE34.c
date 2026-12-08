/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern SeqPlayer *D_8008DF30;
extern s32 D_8008DF50;
extern s32 SeqReadSequence(s32, u8 *);

#define sPlayer D_8008DF30
#define sTableLoaded D_8008DF50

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
