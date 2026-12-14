/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern u8 *gSeqCmdNextArg;
extern void SeqCopyBytes(void *, void *, s32);

#define sNextArg gSeqCmdNextArg

/* Copy the next len bytes of queued command arguments into dst (used by the
 * SeqRun* command handlers). */
void SeqReadArgs(void *dst, s32 len)
{
    SeqCopyBytes(dst, sNextArg, len);
    sNextArg += len;
}
