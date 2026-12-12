#include "offroad_names.h"
/* OFFROAD_TRAILING_ZERO_PADDING */
typedef struct {
    int status;
    void *queue;
    int channel;
    unsigned char id[32];
    unsigned char label[32];
    int version;
    int dir_size;
    int inode_table;
    int minode_table;
    int dir_table;
    int inode_start_page;
    unsigned char banks;
    unsigned char activebank;
} SemanticBlockPfs;
extern int __osPfsSelectBank(SemanticBlockPfs *pfs);
extern int __osContRamRead(void *queue, int channel, unsigned short address,
                        unsigned char *buffer);
extern unsigned short __osSumcalc(unsigned char *data, int count);
int __osBlockSum(SemanticBlockPfs *pfs, unsigned char page_number,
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
