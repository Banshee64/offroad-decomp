#include "offroad_types.h"

extern u32 D_80103A5C;
extern u32 D_800963B0;
extern u32 *D_8010600C;

/* Packed corner fields; names describe arithmetic, not an asset format. */
void func_800436F8(u32 *input, u32 field4, u32 field38) {
#ifdef OFFROAD_HOST_TEST
    u32 base;
    u32 *packet;
#else
    register u32 base __asm__("$7");
    register u32 *packet __asm__("$8");
#endif
    base = D_80103A5C;
    packet = D_8010600C;
    base = (base << 8) | (D_800963B0 + input[14]);
    packet[10] = base;
    packet[11] = base + input[15];
    packet[12] = base + ((input[16] << 8) | input[15]);
    base += input[16] << 8;
    packet[0] = 0x4900;
    packet[13] = base;
    packet[1] = field4 + (input[17] << 1);
    packet[14] = field38 + (input[18] << 8);
}
