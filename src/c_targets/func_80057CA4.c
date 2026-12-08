/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern u8 *D_8008DAD0;
extern void SeqCopyBytes(void *, void *, s32);

#define sNextArg D_8008DAD0

void SeqReadArgs(void *dst, s32 len)
{
    SeqCopyBytes(dst, sNextArg, len);
    sNextArg += len;
}
