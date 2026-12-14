/* kmc-flags: -g */
#include "offroad_types.h"

extern u32 gRandIndexA;
extern float gRandTable[];

/* Next value of the 1024-entry random table gRandTable, cursor gRandIndexA. */
float RandSignedA(void) {
    u32 index = gRandIndexA;
    float sample = gRandTable[index];

    gRandIndexA = (index + 1) & 0x3FF;
    return sample;
}
