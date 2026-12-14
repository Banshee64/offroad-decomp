/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern void SeqDoPauseAll(s32, s32);

/* Mark every active instance pause-pending and queue a pause-all command. */
void SeqRequestPauseAll(s32 silence, s32 saveFlags)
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
        SeqQueueArgs(&silence, 4);
        SeqQueueArgs(&saveFlags, 4);
        SeqUnlock();
    }
}

void SeqRunPauseAll(void)
{
    s32 silence;
    s32 saveFlags;

    SeqReadArgs(&silence, 4);
    SeqReadArgs(&saveFlags, 4);
    SeqDoPauseAll(silence, saveFlags);
}
