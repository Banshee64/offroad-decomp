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
} SemanticRepairPfs;
typedef struct {
    unsigned int repaired;
    unsigned int random;
    unsigned long long serial_mid;
    unsigned long long serial_low;
    unsigned short deviceid;
    unsigned char banks;
    unsigned char version;
    unsigned short checksum;
    unsigned short inverted_checksum;
} SemanticRepairPackId;
extern int __osPfsSelectBank(SemanticRepairPfs *pfs);
extern unsigned int osGetCount(void);
extern int __osContRamRead(void *queue, int channel, unsigned short address,
                        unsigned char *buffer);
extern int __osContRamWrite(void *queue, int channel, unsigned short address,
                        unsigned char *buffer, int force);
static __inline int semantic_repair_id_checksum(
    unsigned short *data, unsigned short *checksum,
    unsigned short *inverted_checksum
) {
    unsigned short value;
    unsigned int offset;
    value = 0;
    *inverted_checksum = 0;
    *checksum = *inverted_checksum;
    for (offset = 0; offset < 28; offset += 2) {
        value = *(unsigned short *)((unsigned char *)data + offset);
        *checksum += value;
        *inverted_checksum += ~value;
    }
    return 0;
}
int __osRepairPackId(SemanticRepairPfs *pfs, SemanticRepairPackId *bad_id,
                  SemanticRepairPackId *new_id) {
    int result;
    unsigned char temp[32];
    unsigned char comparison[32];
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
    new_id->repaired = -1;
    new_id->random = osGetCount();
    new_id->serial_mid = bad_id->serial_mid;
    new_id->serial_low = bad_id->serial_low;
    for (j = 0; j < 62;) {
        pfs->activebank = j;
        result = __osPfsSelectBank(pfs);
        if (result != 0) return result;
        result = __osContRamRead(pfs->queue, pfs->channel, 0, temp);
        if (result != 0) return result;
        temp[0] = j | 0x80;
        for (i = 1; i < 32; i++) temp[i] = ~temp[i];
        result = __osContRamWrite(pfs->queue, pfs->channel, 0, temp, 0);
        if (result != 0) return result;
        result = __osContRamRead(pfs->queue, pfs->channel, 0, comparison);
        if (result != 0) return result;
        for (i = 0; i < 32; i++) {
            if (comparison[i] != temp[i]) break;
        }
        if (i != 32) break;
        if (j > 0) {
            pfs->activebank = 0;
            result = __osPfsSelectBank(pfs);
            if (result != 0) return result;
            result = __osContRamRead(pfs->queue, pfs->channel, 0, temp);
            if (result != 0) return result;
            if (temp[0] != 0x80) break;
        }
        j++;
    }
    pfs->activebank = 0;
    result = __osPfsSelectBank(pfs);
    if (result != 0) return result;
    if (j > 0) mask = 1;
    else mask = 0;
    new_id->deviceid = (bad_id->deviceid & (unsigned short)~1) | mask;
    new_id->banks = j;
    new_id->version = bad_id->version;
    semantic_repair_id_checksum((unsigned short *)new_id, &new_id->checksum,
                                &new_id->inverted_checksum);
    index[0] = 1;
    index[1] = 3;
    index[2] = 4;
    index[3] = 6;
    for (i = 0; i < 4; i++) {
        result = __osContRamWrite(pfs->queue, pfs->channel, index[i],
                               (unsigned char *)new_id, 1);
        if (result != 0) return result;
    }
    result = __osContRamRead(pfs->queue, pfs->channel, 1, temp);
    if (result != 0) return result;
    for (i = 0; i < 32; i++) {
        if (temp[i] != ((unsigned char *)new_id)[i]) return 10;
    }
    return 0;
}
