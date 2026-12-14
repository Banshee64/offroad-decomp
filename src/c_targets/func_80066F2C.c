#include "offroad_names.h"
#include "offroad_os.h"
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
