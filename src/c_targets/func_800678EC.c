#include "offroad_names.h"
#include "offroad_os.h"
/* OFFROAD_TRAILING_ZERO_PADDING */
extern int __osContRamWrite(void *queue, int channel, unsigned short address,
                        unsigned char *buffer, int force);
/* __osPfsSelectBank: selects pfs->activebank by writing it to pak address 0x400. */
int __osPfsSelectBank(OSPfs *pfs) {
    unsigned char block[32];
    int i;
    int result;
    result = 0;
    for (i = 0; i < 32; i++) block[i] = pfs->activebank;
    result = __osContRamWrite(pfs->queue, pfs->channel, 1024, block, 0);
    return result;
}
