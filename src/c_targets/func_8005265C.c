/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

void SeqRequestStop(s32 seqId, s32 on, s32 arg2)
{
    u8 count;
    SeqInstance *inst;
    u8 i;

    if (SeqIsLoaded(seqId) != 0) {
        SeqLock();
        count = gSeqPlayer->numActive;
        inst = gSeqPlayer->instances;
        i = (u8)gSeqMaxInstances;
        if (count != 0) {
            while (i--) {
                if (inst->active) {
                    if (seqId == inst->seqId) {
                        inst->stopPending = 1;
                        inst->pausePending = 0;
                        inst->resumePending = 0;
                    }
                    if (--count == 0) {
                        break;
                    }
                }
                inst++;
            }
        }
        if (on) {
            SeqQueueCommand(SEQ_CMD_STOP_RELEASE);
            SeqQueueArgs(&arg2, 4);
        } else {
            SeqQueueCommand(SEQ_CMD_STOP);
        }
        SeqQueueArgs(&seqId, 4);
        SeqUnlock();
    }
}
