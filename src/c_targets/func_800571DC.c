/* ido: 5.3 */
#include "offroad_types.h"

/* Audio heap allocator stub: the game always passes its own heap, so the
   sequencer never gets memory here (callers treat 0 as failure). */
s32 func_800571DC(void *size)
{
    return 0;
}
