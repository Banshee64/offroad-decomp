#include "offroad_names.h"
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
} SemanticInodePfs;
typedef struct { unsigned short page[128]; } SemanticInode;
extern int __osPfsSelectBank(SemanticInodePfs *pfs);
extern int __osContRamRead(void *queue, int channel, unsigned short address,
                        unsigned char *buffer);
extern int __osContRamWrite(void *queue, int channel, unsigned short address,
                        unsigned char *buffer, int force);
static __inline unsigned short semantic_inode_sum(unsigned char *data,
                                                   int count) {
    int i;
    unsigned int sum;
    unsigned char *current;
    sum = 0;
    current = data;
    for (i = 0; i < count; i++) {
        sum += *current++;
        sum &= 0xffff;
    }
    return sum;
}
int __osPfsRWInode(SemanticInodePfs *pfs, SemanticInode *inode,
                  unsigned char flag, unsigned char bank) {
    unsigned char sum;
    int i;
    int result;
    int offset;
    unsigned char *address;
    if (pfs->activebank != 0) {
        pfs->activebank = 0;
        result = __osPfsSelectBank(pfs);
        if (result != 0) return result;
    }
    if (bank > 0) offset = 1;
    else offset = pfs->inode_start_page;
    if (flag == 1) {
        ((unsigned char *)inode)[1] = semantic_inode_sum(
            (unsigned char *)&inode->page[offset], (128 - offset) * 2);
    }
    for (i = 0; i < 8; i++) {
        address = (unsigned char *)inode->page + i * 32;
        if (flag == 1) {
            result = __osContRamWrite(pfs->queue, pfs->channel,
                pfs->inode_table + bank * 8 + i, address, 0);
            result = __osContRamWrite(pfs->queue, pfs->channel,
                pfs->minode_table + bank * 8 + i, address, 0);
        } else {
            result = __osContRamRead(pfs->queue, pfs->channel,
                pfs->inode_table + bank * 8 + i, address);
        }
        if (result != 0) return result;
    }
    if (flag == 0) {
        sum = semantic_inode_sum((unsigned char *)&inode->page[offset],
                                 (128 - offset) * 2);
        if (sum != ((unsigned char *)inode)[1]) {
            for (i = 0; i < 8; i++) {
                address = (unsigned char *)inode->page + i * 32;
                result = __osContRamRead(pfs->queue, pfs->channel,
                    pfs->minode_table + bank * 8 + i, address);
            }
            if (sum != ((unsigned char *)inode)[1]) return 3;
            for (i = 0; i < 8; i++) {
                address = (unsigned char *)inode->page + i * 32;
                result = __osContRamWrite(pfs->queue, pfs->channel,
                    pfs->inode_table + bank * 8 + i, address, 0);
            }
        } else {
            for (i = 0; i < 8; i++) {
                address = (unsigned char *)inode->page + i * 32;
                result = __osContRamWrite(pfs->queue, pfs->channel,
                    pfs->minode_table + bank * 8 + i, address, 0);
            }
        }
    }
    return 0;
}
