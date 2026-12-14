#include "offroad_names.h"
#include "offroad_os.h"
extern int __osPfsSelectBank(OSPfs *pfs);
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
