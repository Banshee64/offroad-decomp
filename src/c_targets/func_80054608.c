/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

void SeqRequestStopTag(s32 seqId, s32 on, s32 arg2)
{
    u8 count;
    SeqInstance *inst;
    u8 i;

    if (SeqIsOpen() != 0) {
        SeqLock();
        count = gSeqPlayer->numActive;
        inst = gSeqPlayer->instances;
        i = (u8)gSeqMaxInstances;
        if (count != 0) {
            while (i--) {
                if (inst->active) {
                    if (seqId == inst->tag) {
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
            SeqQueueCommand(SEQ_CMD_STOP_TAG_RELEASE);
            SeqQueueArgs(&arg2, 4);
        } else {
            SeqQueueCommand(SEQ_CMD_STOP_TAG);
        }
        SeqQueueArgs(&seqId, 4);
        SeqUnlock();
    }
}
