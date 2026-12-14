/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

/* State of the instances started with tag: 1 none, 2 stopped, 3 playing (the
 * last match wins). */
s32 SeqGetTagState(s32 tag)
{
    s32 pad[2]; /* stack padding: retail frame size */
    s32 result;
    u8 i;
    u8 count;
    SeqInstance *inst;

    if (SeqIsOpen() == 0) {
        return 1;
    }
    result = 1;
    SeqLock();
    i = (u8)gSeqMaxInstances;
    count = gSeqPlayer->numActive;
    inst = gSeqPlayer->instances;
    if (count != 0) {
        while (i--) {
            if (inst->active) {
                if (tag == inst->tag) {
                    if (inst->state == SEQ_STATE_STOPPED) {
                        result = 2;
                    } else if (inst->state == SEQ_STATE_PLAYING) {
                        result = 3;
                    }
                }
                if (--count == 0) {
                    break;
                }
            }
            inst++;
        }
    }
    SeqUnlock();
    return result;
}
