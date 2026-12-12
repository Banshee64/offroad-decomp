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
} SemanticRepairIdPfs;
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
} SemanticRepairIdPack;
extern int __osPfsSelectBank(SemanticRepairIdPfs *pfs);
extern int __osContRamRead(void *queue, int channel, unsigned short address,
                        unsigned char *buffer);
extern int __osIdCheckSum(unsigned short *data, unsigned short *checksum,
                        unsigned short *inverted_checksum);
extern int __osCheckPackId(SemanticRepairIdPfs *pfs,
                        SemanticRepairIdPack *id);
extern int __osRepairPackId(SemanticRepairIdPfs *pfs,
                        SemanticRepairIdPack *bad_id,
                        SemanticRepairIdPack *new_id);
int osPfsRepairId(SemanticRepairIdPfs *pfs) {
    int i;
    unsigned short sum;
    unsigned short inverted_sum;
    unsigned char temp[32];
    SemanticRepairIdPack new_id;
    int result;
    SemanticRepairIdPack *id;
    if (pfs->activebank != 0) {
        pfs->activebank = 0;
        result = __osPfsSelectBank(pfs);
        if (result != 0) return result;
    }
    result = __osContRamRead(pfs->queue, pfs->channel, 1, temp);
    if (result != 0) return result;
    __osIdCheckSum((unsigned short *)temp, &sum, &inverted_sum);
    id = (SemanticRepairIdPack *)temp;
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
