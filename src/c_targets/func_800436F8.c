/* kmc-flags: -g */
#include "offroad_types.h"

extern u32 D_80103A5C;
extern u32 D_800963B0;
extern u32 *gSpriteQuad;

void SpriteQuadSetTexture(u32 *input, u32 field4, u32 field38) {
    u32 *packet = gSpriteQuad;
    u32 base = (D_80103A5C << 8) | (D_800963B0 + input[14]);
    packet[10] = base;
    packet[11] = base + input[15];
    packet[12] = base + ((input[16] << 8) | input[15]);
    packet[13] = base + (input[16] << 8);
    packet[0] = 0x4900;
    packet[1] = field4 + (input[17] << 1);
    packet[14] = field38 + (input[18] << 8);
}
