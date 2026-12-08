/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

/* The instance behind a held handle, or 0. */
SeqInstance *SeqGetInstance(s32 handle)
{
    SeqInstance *inst;

    if (handle > 0 && (u32)handle <= gSeqMaxInstances) {
        inst = &gSeqPlayer->instances[(handle - 1) & 0xFF];
        if (inst->held) {
            return inst;
        }
    }
    return 0;
}
