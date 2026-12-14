/* kmc-flags: -g */
#include "offroad_types.h"
extern u8 gSiQueue[];
extern int osPfsInit(void *, void *, u32);
/* osPfsInit on the SI queue. */
int PakInit(void *pfs, u32 channel) {
    int result = osPfsInit(gSiQueue, pfs, channel);
    return result;
}
