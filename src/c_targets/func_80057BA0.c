/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern volatile s32 D_80084B7C;
extern s32 D_80084B80;
extern u8 D_8008D8D0[];

#define sNumCmds D_80084B7C
#define sQueueFull D_80084B80
#define sCmds D_8008D8D0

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
