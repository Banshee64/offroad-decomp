/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

/* Mark the instances started with tag stop-pending and queue a stop-tag
 * command (with a voice release time when useRelease is set). */
void SeqRequestStopTag(s32 tag, s32 useRelease, s32 release)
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
                    if (tag == inst->tag) {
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
        if (useRelease) {
            SeqQueueCommand(SEQ_CMD_STOP_TAG_RELEASE);
            SeqQueueArgs(&release, 4);
        } else {
            SeqQueueCommand(SEQ_CMD_STOP_TAG);
        }
        SeqQueueArgs(&tag, 4);
        SeqUnlock();
    }
}
