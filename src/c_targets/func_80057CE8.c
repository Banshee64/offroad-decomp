/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern void (*D_80084B40[])(void);
extern volatile s32 D_80084B7C;
extern s32 D_80084B80;
extern u8 *D_80084B84;
extern u8 D_8008B8D0[];
extern u8 D_8008D8D0[];
extern u8 *D_8008DAD0;

#define sCmdFuncs D_80084B40
#define sNumCmds D_80084B7C
#define sQueueFull D_80084B80
#define sArgsEnd D_80084B84
#define sArgs D_8008B8D0
#define sCmds D_8008D8D0
#define sNextArg D_8008DAD0

/* Run the queued commands, then reset the queue. */
void SeqRunCommands(void)
{
    s32 i;

    sQueueFull = 0;
    sNextArg = sArgs;
    for (i = 0; i < sNumCmds; i++) {
        sCmdFuncs[sCmds[i]]();
    }
    SeqLock();
    sNumCmds = 0;
    sArgsEnd = sArgs;
    SeqUnlock();
}
