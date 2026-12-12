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
} SemanticGetIdPfs;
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
} SemanticGetPackId;
extern int __osPfsSelectBank(SemanticGetIdPfs *pfs);
extern int __osContRamRead(void *queue, int channel, unsigned short address,
                        unsigned char *buffer);
extern int __osCheckPackId(SemanticGetIdPfs *pfs, SemanticGetPackId *id);
extern int __osRepairPackId(SemanticGetIdPfs *pfs, SemanticGetPackId *bad_id,
                        SemanticGetPackId *new_id);
static __inline int semantic_get_id_checksum(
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
int __osGetId(SemanticGetIdPfs *pfs) {
    int i;
    unsigned short sum;
    unsigned short inverted_sum;
    unsigned char temp[32];
    SemanticGetPackId new_id;
    int result;
    SemanticGetPackId *id;
    if (pfs->activebank != 0) {
        pfs->activebank = 0;
        result = __osPfsSelectBank(pfs);
        if (result != 0) return result;
    }
    result = __osContRamRead(pfs->queue, pfs->channel, 1, temp);
    if (result != 0) return result;
    semantic_get_id_checksum((unsigned short *)temp, &sum, &inverted_sum);
    id = (SemanticGetPackId *)temp;
    if (id->checksum != sum || id->inverted_checksum != inverted_sum) {
        result = __osCheckPackId(pfs, id);
        if (result == 10) {
            result = __osRepairPackId(pfs, id, &new_id);
            if (result != 0) return result;
            id = &new_id;
        } else if (result != 0) {
            return result;
        }
    }
    if ((id->deviceid & 1) == 0) {
        result = __osRepairPackId(pfs, id, &new_id);
        if (result != 0) return result;
        id = &new_id;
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
