/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_racer.h"

extern u32 gRandIndex;
extern u32 gRandIndexA;

/* Seed both random-table cursors (gRandIndex, gRandIndexA) with seed & 0x3FF. */
void RandSetIndex(u32 seed)
{
    seed &= 0x3FF;
    gRandIndex = seed;
    gRandIndexA = seed;
}
