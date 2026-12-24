/* libultra: __osSumcalc, __osIdCheckSum, __osRepairPackId, __osCheckPackId, __osGetId, __osCheckId, __osPfsRWInode, __osPfsSelectBank. One retail object (contpfs.o in the SDK archive). The bank select (pfsselectbank.o in the SDK archive) is part of this object here: no pad words separate them. */
/* module: 0x80066EB0 0x80067940 */
#include "offroad_names.h"
#include "offroad_os.h"

/* __osSumcalc: 16-bit sum of count bytes. */
unsigned short __osSumcalc(unsigned char *data, int count) {
    int i;
    unsigned int sum = 0;
    unsigned char *current = data;
    for (i = 0; i < count; i++) {
        sum += *current++;
        sum &= 0xffff;
    }
    return sum;
}

/* __osIdCheckSum: sum and inverted sum of the first 14 halfwords of a pack id block. */
int __osIdCheckSum(unsigned short *data, unsigned short *checksum,
                  unsigned short *invertedChecksum) {
    unsigned short value;
    unsigned int offset;
    value = 0;
    *invertedChecksum = 0;
    *checksum = *invertedChecksum;
    for (offset = 0; offset < 28; offset += 2) {
        value = *(unsigned short *)((unsigned char *)data + offset);
        *checksum += value;
        *invertedChecksum += ~value;
    }
    return 0;
}

extern int __osPfsSelectBank(OSPfs *pfs);
extern unsigned int osGetCount(void);
extern int __osContRamRead(void *queue, int channel, unsigned short address,
                        unsigned char *buffer);
extern int __osContRamWrite(void *queue, int channel, unsigned short address,
                        unsigned char *buffer, int force);
/*
 * __osRepairPackId: rebuilds a Controller Pak id: counts the banks that hold a
 * written pattern (up to 62), keeps the serial and version, stamps a new random
 * value and checksums, writes the id to its four copies and verifies block 1.
 * Returns 10 (PFS_ERR_ID_FATAL) if the read-back differs.
 */
static __inline int semantic_repair_id_checksum(
    unsigned short *data, unsigned short *checksum,
    unsigned short *invertedChecksum
) {
    unsigned short value;
    unsigned int offset;
    value = 0;
    *invertedChecksum = 0;
    *checksum = *invertedChecksum;
    for (offset = 0; offset < 28; offset += 2) {
        value = *(unsigned short *)((unsigned char *)data + offset);
        *checksum += value;
        *invertedChecksum += ~value;
    }
    return 0;
}
int __osRepairPackId(OSPfs *pfs, __OSPackId *badId,
                  __OSPackId *newId) {
    int result;
    unsigned char block[32];
    unsigned char readBack[32];
    unsigned char mask;
    int i;
    int j;
    unsigned short index[4];
    result = 0;
    mask = 0;
    if (pfs->activebank != 0) {
        pfs->activebank = 0;
        result = __osPfsSelectBank(pfs);
        if (result != 0) return result;
    }
    newId->repaired = -1;
    newId->random = osGetCount();
    newId->serial_mid = badId->serial_mid;
    newId->serial_low = badId->serial_low;
    for (j = 0; j < 62;) {
        pfs->activebank = j;
        result = __osPfsSelectBank(pfs);
        if (result != 0) return result;
        result = __osContRamRead(pfs->queue, pfs->channel, 0, block);
        if (result != 0) return result;
        block[0] = j | 0x80;
        for (i = 1; i < 32; i++) block[i] = ~block[i];
        result = __osContRamWrite(pfs->queue, pfs->channel, 0, block, 0);
        if (result != 0) return result;
        result = __osContRamRead(pfs->queue, pfs->channel, 0, readBack);
        if (result != 0) return result;
        for (i = 0; i < 32; i++) {
            if (readBack[i] != block[i]) break;
        }
        if (i != 32) break;
        if (j > 0) {
            pfs->activebank = 0;
            result = __osPfsSelectBank(pfs);
            if (result != 0) return result;
            result = __osContRamRead(pfs->queue, pfs->channel, 0, block);
            if (result != 0) return result;
            if (block[0] != 0x80) break;
        }
        j++;
    }
    pfs->activebank = 0;
    result = __osPfsSelectBank(pfs);
    if (result != 0) return result;
    if (j > 0) mask = 1;
    else mask = 0;
    newId->deviceid = (badId->deviceid & (unsigned short)~1) | mask;
    newId->banks = j;
    newId->version = badId->version;
    semantic_repair_id_checksum((unsigned short *)newId, &newId->checksum,
                                &newId->inverted_checksum);
    index[0] = 1;
    index[1] = 3;
    index[2] = 4;
    index[3] = 6;
    for (i = 0; i < 4; i++) {
        result = __osContRamWrite(pfs->queue, pfs->channel, index[i],
                               (unsigned char *)newId, 1);
        if (result != 0) return result;
    }
    result = __osContRamRead(pfs->queue, pfs->channel, 1, block);
    if (result != 0) return result;
    for (i = 0; i < 32; i++) {
        if (block[i] != ((unsigned char *)newId)[i]) return 10;
    }
    return 0;
}

extern int __osContRamRead(void *queue, int channel, unsigned short address,
                        unsigned char *buffer);
extern int __osContRamWrite(void *queue, int channel, unsigned short address,
                        unsigned char *buffer, int force);
/*
 * __osCheckPackId: finds the first backup id copy (blocks 3, 4, 6) with valid
 * checksums and writes it over the other copies; 10 (PFS_ERR_ID_FATAL) if none.
 */
static __inline int semantic_check_id_checksum(unsigned short *data,
                                      unsigned short *checksum,
                                      unsigned short *invertedChecksum) {
    unsigned short value;
    unsigned int offset;
    value = 0;
    *invertedChecksum = 0;
    *checksum = *invertedChecksum;
    for (offset = 0; offset < 28; offset += 2) {
        value = *(unsigned short *)((unsigned char *)data + offset);
        *checksum += value;
        *invertedChecksum += ~value;
    }
    return 0;
}
int __osCheckPackId(OSPfs *pfs, __OSPackId *packId) {
    unsigned short index[4];
    int result;
    unsigned short sum;
    unsigned short invertedSum;
    int i;
    int j;
    result = 0;
    if (pfs->activebank != 0) {
        pfs->activebank = 0;
        result = __osPfsSelectBank(pfs);
        if (result != 0) return result;
    }
    index[0] = 1;
    index[1] = 3;
    index[2] = 4;
    index[3] = 6;
    for (i = 1; i < 4; i++) {
        result = __osContRamRead(pfs->queue, pfs->channel, index[i],
                               (unsigned char *)packId);
        if (result != 0) return result;
        semantic_check_id_checksum((unsigned short *)packId, &sum,
                                   &invertedSum);
        if (packId->checksum == sum &&
            packId->inverted_checksum == invertedSum) break;
    }
    if (i == 4) return 10;
    for (j = 0; j < 4; j++) {
        if (j != i) {
            result = __osContRamWrite(pfs->queue, pfs->channel, index[j],
                                   (unsigned char *)packId, 1);
            if (result != 0) return result;
        }
    }
    return 0;
}

extern int __osContRamRead(void *queue, int channel, unsigned short address,
                        unsigned char *buffer);
extern int __osCheckPackId(OSPfs *pfs, __OSPackId *id);
extern int __osRepairPackId(OSPfs *pfs, __OSPackId *bad_id,
                        __OSPackId *new_id);
/*
 * __osGetId: reads the pack id (block 1); if its checksums fail, recovers it from
 * a backup copy (__osCheckPackId) or rebuilds it (__osRepairPackId). Fills
 * pfs id, version, bank count and the inode/directory page layout, and reads
 * the label (block 7). Returns 11 (PFS_ERR_DEVICE) if the id stays unusable.
 */
static __inline int semantic_get_id_checksum(
    unsigned short *data, unsigned short *checksum,
    unsigned short *invertedChecksum
) {
    unsigned short value;
    unsigned int offset;
    value = 0;
    *invertedChecksum = 0;
    *checksum = *invertedChecksum;
    for (offset = 0; offset < 28; offset += 2) {
        value = *(unsigned short *)((unsigned char *)data + offset);
        *checksum += value;
        *invertedChecksum += ~value;
    }
    return 0;
}
int __osGetId(OSPfs *pfs) {
    int i;
    unsigned short sum;
    unsigned short invertedSum;
    unsigned char block[32];
    __OSPackId newId;
    int result;
    __OSPackId *id;
    if (pfs->activebank != 0) {
        pfs->activebank = 0;
        result = __osPfsSelectBank(pfs);
        if (result != 0) return result;
    }
    result = __osContRamRead(pfs->queue, pfs->channel, 1, block);
    if (result != 0) return result;
    semantic_get_id_checksum((unsigned short *)block, &sum, &invertedSum);
    id = (__OSPackId *)block;
    if (id->checksum != sum || id->inverted_checksum != invertedSum) {
        result = __osCheckPackId(pfs, id);
        if (result == 10) {
            result = __osRepairPackId(pfs, id, &newId);
            if (result != 0) return result;
            id = &newId;
        } else if (result != 0) {
            return result;
        }
    }
    if ((id->deviceid & 1) == 0) {
        result = __osRepairPackId(pfs, id, &newId);
        if (result != 0) return result;
        id = &newId;
        if ((id->deviceid & 1) == 0) return 11;
    }
    for (i = 0; i < 32; i++) pfs->id[i] = ((unsigned char *)id)[i];
    pfs->version = id->version;
    pfs->banks = id->banks;
    pfs->inode_start_page = pfs->banks * 2 + 3;
    pfs->dir_size = 16;
    pfs->inode_table = 8;
    pfs->minode_table = (pfs->banks + 1) * 8;
    pfs->dir_table = pfs->minode_table + pfs->banks * 8;
    result = __osContRamRead(pfs->queue, pfs->channel, 7, pfs->label);
    if (result != 0) return result;
    return 0;
}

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
