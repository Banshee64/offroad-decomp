#include "offroad_names.h"
#include "offroad_os.h"
extern int __osPfsSelectBank(OSPfs *pfs);
extern int __osContRamRead(void *queue, int channel, unsigned short address,
                        unsigned char *buffer);
int __osCheckId(OSPfs *pfs) {
    int i;
    unsigned char temp[32];
    int result;
    if (pfs->activebank != 0) {
        pfs->activebank = 0;
        result = __osPfsSelectBank(pfs);
        if (result != 0) return result;
    }
    result = __osContRamRead(pfs->queue, pfs->channel, 1, temp);
    if (result != 0) {
        if (result != 2) return result;
        result = __osContRamRead(pfs->queue, pfs->channel, 1, temp);
        if (result != 0) return result;
    }
    for (i = 0; i < 32; i++) {
        if (pfs->id[i] != temp[i]) return 2;
    }
    return 0;
}
