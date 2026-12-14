/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern void (*gSeqCmdFuncs[])(void);
extern volatile s32 gSeqNumCmds;
extern s32 gSeqCmdQueueFull;
extern u8 *gSeqCmdArgsEnd;
extern u8 gSeqCmdArgs[];
extern u8 gSeqCmds[];
extern u8 *gSeqCmdNextArg;

#define sCmdFuncs gSeqCmdFuncs
#define sNumCmds gSeqNumCmds
#define sQueueFull gSeqCmdQueueFull
#define sArgsEnd gSeqCmdArgsEnd
#define sArgs gSeqCmdArgs
#define sCmds gSeqCmds
#define sNextArg gSeqCmdNextArg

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
