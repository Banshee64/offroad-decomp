/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern volatile s32 gSeqNumCmds;
extern s32 gSeqCmdQueueFull;
extern u8 *gSeqCmdArgsEnd;
extern u8 gSeqCmdArgs[];
extern void SeqCopyBytes(u8 *, void *, s32);

#define sNumCmds gSeqNumCmds
#define sQueueFull gSeqCmdQueueFull
#define sArgsEnd gSeqCmdArgsEnd
#define sArgs gSeqCmdArgs

/* Append a command argument to the queue; drop the command on overflow. */
void SeqQueueArgs(void *data, s32 len)
{
    if (sQueueFull == 0) {
        if (sArgs - sArgsEnd + 0x2000 >= len) {
            SeqCopyBytes(sArgsEnd, data, len);
            sArgsEnd += len;
        } else {
            if (sNumCmds > 0) {
                sNumCmds--;
            }
            sQueueFull = 1;
        }
    }
}
