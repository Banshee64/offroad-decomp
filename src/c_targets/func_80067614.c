#include "offroad_names.h"
#include "offroad_os.h"
extern int __osPfsSelectBank(OSPfs *pfs);
extern int __osContRamRead(void *queue, int channel, unsigned short address,
                        unsigned char *buffer);
extern int __osContRamWrite(void *queue, int channel, unsigned short address,
                        unsigned char *buffer, int force);
/*
 * __osPfsRWInode: writes (flag 1, with a new checksum, to both the inode and its
 * mirror) or reads (flag 0) the inode table of `bank`; a read with a bad
 * checksum falls back to the mirror and rewrites the main copy, or returns 3
 * (PFS_ERR_INCONSISTENT).
 */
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
int __osPfsRWInode(OSPfs *pfs, __OSInode *inode,
                  unsigned char flag, unsigned char bank) {
    unsigned char sum;
    int i;
    int result;
    int offset;
    unsigned char *pagePtr;
    if (pfs->activebank != 0) {
        pfs->activebank = 0;
        result = __osPfsSelectBank(pfs);
        if (result != 0) return result;
    }
    if (bank > 0) offset = 1;
    else offset = pfs->inode_start_page;
    if (flag == 1) {
        ((unsigned char *)inode)[1] = semantic_inode_sum(
            (unsigned char *)&inode->inode_page[offset], (128 - offset) * 2);
    }
    for (i = 0; i < 8; i++) {
        pagePtr = (unsigned char *)inode->inode_page + i * 32;
        if (flag == 1) {
            result = __osContRamWrite(pfs->queue, pfs->channel,
                pfs->inode_table + bank * 8 + i, pagePtr, 0);
            result = __osContRamWrite(pfs->queue, pfs->channel,
                pfs->minode_table + bank * 8 + i, pagePtr, 0);
        } else {
            result = __osContRamRead(pfs->queue, pfs->channel,
                pfs->inode_table + bank * 8 + i, pagePtr);
        }
        if (result != 0) return result;
    }
    if (flag == 0) {
        sum = semantic_inode_sum((unsigned char *)&inode->inode_page[offset],
                                 (128 - offset) * 2);
        if (sum != ((unsigned char *)inode)[1]) {
            for (i = 0; i < 8; i++) {
                pagePtr = (unsigned char *)inode->inode_page + i * 32;
                result = __osContRamRead(pfs->queue, pfs->channel,
                    pfs->minode_table + bank * 8 + i, pagePtr);
            }
            if (sum != ((unsigned char *)inode)[1]) return 3;
            for (i = 0; i < 8; i++) {
                pagePtr = (unsigned char *)inode->inode_page + i * 32;
                result = __osContRamWrite(pfs->queue, pfs->channel,
                    pfs->inode_table + bank * 8 + i, pagePtr, 0);
            }
        } else {
            for (i = 0; i < 8; i++) {
                pagePtr = (unsigned char *)inode->inode_page + i * 32;
                result = __osContRamWrite(pfs->queue, pfs->channel,
                    pfs->minode_table + bank * 8 + i, pagePtr, 0);
            }
        }
    }
    return 0;
}
