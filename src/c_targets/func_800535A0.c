/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern void SeqDoPause(s32, s32);

void SeqRequestPause(s32 seqId, s32 arg1)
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
        SeqQueueArgs(&arg1, 4);
        SeqUnlock();
    }
}

void SeqRunPause(void)
{
    s32 a;
    s32 b;

    SeqReadArgs(&a, 4);
    SeqReadArgs(&b, 4);
    SeqDoPause(a, b);
}
