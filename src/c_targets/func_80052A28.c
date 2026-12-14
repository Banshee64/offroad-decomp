/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

/* Mark every active instance stop-pending and queue a stop-all command (with
 * a voice release time when useRelease is set). */
void SeqRequestStopAll(s32 useRelease, s32 release)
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
                    inst->stopPending = 1;
                    inst->pausePending = 0;
                    inst->resumePending = 0;
                    if (--count == 0) {
                        break;
                    }
                }
                inst++;
            }
        }
        if (useRelease) {
            SeqQueueCommand(SEQ_CMD_STOP_ALL_RELEASE);
            SeqQueueArgs(&release, 4);
        } else {
            SeqQueueCommand(SEQ_CMD_STOP_ALL);
        }
        SeqUnlock();
    }
}
