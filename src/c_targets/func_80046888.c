/* kmc-flags: -g */
#include "offroad_types.h"

extern u32 gRandIndex;
extern float gRandTable[];

/* Next value of the 1024-entry random table gRandTable, cursor gRandIndex. */
float RandSigned(void) {
    u32 index = gRandIndex;
    float sample = gRandTable[index];
    gRandIndex = (index + 1) & 0x3FF;
    return sample;
}
