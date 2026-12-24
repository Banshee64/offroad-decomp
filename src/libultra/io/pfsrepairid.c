/* libultra: osPfsRepairId. One retail object (pfsrepairid.o in the SDK archive). */
/* module: 0x8005FFF0 0x800601B0 */
#include "offroad_names.h"
#include "offroad_os.h"

extern int __osPfsSelectBank(OSPfs *pfs);
extern int __osContRamRead(void *queue, int channel, unsigned short address,
                        unsigned char *buffer);
extern int __osIdCheckSum(unsigned short *data, unsigned short *checksum,
                        unsigned short *inverted_checksum);
extern int __osCheckPackId(OSPfs *pfs,
                        __OSPackId *id);
extern int __osRepairPackId(OSPfs *pfs,
                        __OSPackId *bad_id,
                        __OSPackId *new_id);
/* osPfsRepairId: reread and validate the pak id block (repairing it when
 * bad) and refill the OSPfs layout fields. */
int osPfsRepairId(OSPfs *pfs) {
    int i;
    unsigned short sum;
    unsigned short inverted_sum;
    unsigned char temp[32];
    __OSPackId new_id;
    int result;
    __OSPackId *id;
    if (pfs->activebank != 0) {
        pfs->activebank = 0;
        result = __osPfsSelectBank(pfs);
        if (result != 0) return result;
    }
    result = __osContRamRead(pfs->queue, pfs->channel, 1, temp);
    if (result != 0) return result;
    __osIdCheckSum((unsigned short *)temp, &sum, &inverted_sum);
    id = (__OSPackId *)temp;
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
