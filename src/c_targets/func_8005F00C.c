#include "offroad_names.h"
#include "offroad_os.h"
extern int __osPfsSelectBank(OSPfs *pfs);
extern int __osContRamWrite(void *queue, int channel, unsigned short address,
                        unsigned char *buffer, int force);
/* __osClearPage: write the 32-byte buffer over the 8 blocks of one page in
 * the given bank, then reselect bank 0. */
int __osClearPage(OSPfs *pfs, int page_number,
                  unsigned char *data, unsigned char bank) {
    int i;
    int result;
    result = 0;
    pfs->activebank = bank;
    result = __osPfsSelectBank(pfs);
    if (result != 0) return result;
    for (i = 0; i < 8; i++) {
        result = __osContRamWrite(pfs->queue, pfs->channel,
            page_number * 8 + i, data, 0);
        if (result != 0) break;
    }
    pfs->activebank = 0;
    result = __osPfsSelectBank(pfs);
    return result;
}
