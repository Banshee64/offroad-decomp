#include "offroad_names.h"
#include "offroad_os.h"
/* OFFROAD_TRAILING_ZERO_PADDING */
extern int __osPfsSelectBank(OSPfs *pfs);
extern int __osContRamRead(void *queue, int channel, unsigned short address,
                        unsigned char *buffer);
extern unsigned short __osSumcalc(unsigned char *data, int count);
/* __osBlockSum: add the checksum of the 8 blocks of one page to *sum. */
int __osBlockSum(OSPfs *pfs, unsigned char page_number,
                  unsigned short *sum, unsigned char bank) {
    int i;
    int result;
    unsigned char data[32];
    result = 0;
    pfs->activebank = bank;
    result = __osPfsSelectBank(pfs);
    if (result != 0) return result;
    for (i = 0; i < 8; i++) {
        result = __osContRamRead(pfs->queue, pfs->channel,
            page_number * 8 + i, data);
        if (result != 0) {
            pfs->activebank = 0;
            __osPfsSelectBank(pfs);
            return result;
        }
        *sum = *sum + __osSumcalc(data, sizeof(data));
    }
    pfs->activebank = 0;
    result = __osPfsSelectBank(pfs);
    return result;
}
