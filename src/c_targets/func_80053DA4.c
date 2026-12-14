/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern void SeqDoResumeAll(s32);

/* Mark every active instance resume-pending and queue a resume-all command. */
void SeqRequestResumeAll(s32 restore)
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
                    inst->resumePending = 1;
                    if (--count == 0) {
                        break;
                    }
                }
                inst++;
            }
        }
        SeqQueueCommand(SEQ_CMD_RESUME_ALL);
        SeqQueueArgs(&restore, 4);
        SeqUnlock();
    }
}

void SeqRunResumeAll(void)
{
    s32 restore;

    SeqReadArgs(&restore, 4);
    SeqDoResumeAll(restore);
}
