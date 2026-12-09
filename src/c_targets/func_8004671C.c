/* kmc-flags: -g */
#include "offroad_types.h"

extern u32 gRandIndex;

/* Advance the shared frame identifier. */
void RandSkip(void)
{
    gRandIndex++;
}
