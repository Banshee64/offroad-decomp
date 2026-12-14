/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern void SeqDoPause(s32, s32);

/* Mark the instances of seqId pause-pending and queue a pause command; mode 1
 * also silences their voices (SeqDoPause). */
void SeqRequestPause(s32 seqId, s32 mode)
{
    s32 count;
    SeqInstance *inst;
    u32 n;

    if (SeqIsLoaded(seqId) != 0) {
        SeqLock();
        count = gSeqPlayer->numActive;
        inst = gSeqPlayer->instances;
        n = gSeqMaxInstances;
        if (count != 0) {
            while (n--) {
                if (inst->active) {
                    count--;
                    if (seqId == inst->seqId) {
                        inst->pausePending = 1;
                    }
                    if (count == 0) {
                        break;
                    }
                }
                inst++;
            }
        }
        SeqQueueCommand(SEQ_CMD_PAUSE);
        SeqQueueArgs(&seqId, 4);
        SeqQueueArgs(&mode, 4);
        SeqUnlock();
    }
}

void SeqRunPause(void)
{
    s32 seqId;
    s32 mode;

    SeqReadArgs(&seqId, 4);
    SeqReadArgs(&mode, 4);
    SeqDoPause(seqId, mode);
}
