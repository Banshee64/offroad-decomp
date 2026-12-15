/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_os.h"
/* osPfsInit on the SI queue. */
s32 PakInit(OSPfs *pfs, u32 channel) {
    int result = osPfsInit(&gSiQueue, pfs, channel);
    return result;
}
