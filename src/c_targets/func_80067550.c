#include "offroad_names.h"
#include "offroad_os.h"
extern int __osPfsSelectBank(OSPfs *pfs);
extern int __osContRamRead(void *queue, int channel, unsigned short address,
                        unsigned char *buffer);
/*
 * __osCheckId: re-reads the pack id (block 1, one retry on PFS_ERR_NEW_PACK) and
 * returns 2 (PFS_ERR_NEW_PACK) if it differs from pfs->id.
 */
int __osCheckId(OSPfs *pfs) {
    int i;
    unsigned char block[32];
    int result;
    if (pfs->activebank != 0) {
        pfs->activebank = 0;
        result = __osPfsSelectBank(pfs);
        if (result != 0) return result;
    }
    result = __osContRamRead(pfs->queue, pfs->channel, 1, block);
    if (result != 0) {
        if (result != 2) return result;
        result = __osContRamRead(pfs->queue, pfs->channel, 1, block);
        if (result != 0) return result;
    }
    for (i = 0; i < 32; i++) {
        if (pfs->id[i] != block[i]) return 2;
    }
    return 0;
}
