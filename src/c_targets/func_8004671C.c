/* kmc-flags: -g */
#include "offroad_types.h"

extern u32 gRandIndex;

/* Skip one entry of the random table (cursor gRandIndex). */
void RandSkip(void)
{
    gRandIndex++;
}
