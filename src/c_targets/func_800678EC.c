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
} SemanticSelectPfs;
extern int __osContRamWrite(void *queue, int channel, unsigned short address,
                        unsigned char *buffer, int force);
int __osPfsSelectBank(SemanticSelectPfs *pfs) {
    unsigned char temp[32];
    int i;
    int result;
    result = 0;
    for (i = 0; i < 32; i++) temp[i] = pfs->activebank;
    result = __osContRamWrite(pfs->queue, pfs->channel, 1024, temp, 0);
    return result;
}
