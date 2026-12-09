/* kmc-flags: -g */
#include "offroad_types.h"

extern u32 gRandIndexA;
extern float gRandTable[];

/* Read one sample from the 1024-entry ring and advance its cursor. */
float RandSignedA(void) {
    u32 index = gRandIndexA;
    float sample = gRandTable[index];

    gRandIndexA = (index + 1) & 0x3FF;
    return sample;
}
