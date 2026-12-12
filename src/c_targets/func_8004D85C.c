/* kmc-flags: -g */
#include "offroad_types.h"
extern u8 gSiQueue[];
extern int osPfsInit(void *, void *, u32);
int PakInit(void *a, u32 b) {
    int result = osPfsInit(gSiQueue, a, b);
    return result;
}
