/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern volatile s32 gSeqNumCmds;
extern s32 gSeqCmdQueueFull;
extern u8 gSeqCmds[];

#define sNumCmds gSeqNumCmds
#define sQueueFull gSeqCmdQueueFull
#define sCmds gSeqCmds

/* Queue a command id; flag an overflow when the queue is full. */
void SeqQueueCommand(s32 cmd)
{
    if (sQueueFull == 0) {
        if (sNumCmds < 0x200) {
            sCmds[sNumCmds++] = cmd;
            return;
        }
        sQueueFull = 1;
    }
}
