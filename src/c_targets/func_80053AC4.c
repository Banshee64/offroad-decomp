/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern void SeqDoPauseAll(s32, s32);

void SeqRequestPauseAll(s32 arg0, s32 arg1)
{
    s32 count;
    SeqInstance *inst;
    u32 n;

    if (SeqIsOpen() != 0) {
        SeqLock();
        count = gSeqPlayer->numActive;
        inst = gSeqPlayer->instances;
        n = gSeqMaxInstances;
        if (count != 0) {
            while (n--) {
                if (inst->active) {
                    inst->pausePending = 1;
                    if (--count == 0) {
                        break;
                    }
                }
                inst++;
            }
        }
        SeqQueueCommand(SEQ_CMD_PAUSE_ALL);
        SeqQueueArgs(&arg0, 4);
        SeqQueueArgs(&arg1, 4);
        SeqUnlock();
    }
}

void SeqRunPauseAll(void)
{
    s32 a;
    s32 b;

    SeqReadArgs(&a, 4);
    SeqReadArgs(&b, 4);
    SeqDoPauseAll(a, b);
}
