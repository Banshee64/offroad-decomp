/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern volatile s32 D_80084B7C;
extern s32 D_80084B80;
extern u8 *D_80084B84;
extern u8 D_8008B8D0[];
extern void SeqCopyBytes(u8 *, void *, s32);

#define sNumCmds D_80084B7C
#define sQueueFull D_80084B80
#define sArgsEnd D_80084B84
#define sArgs D_8008B8D0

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
