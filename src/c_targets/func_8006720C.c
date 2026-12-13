#include "offroad_names.h"
#include "offroad_os.h"
extern int __osPfsSelectBank(OSPfs *pfs);
extern int __osContRamRead(void *queue, int channel, unsigned short address,
                        unsigned char *buffer);
extern int __osContRamWrite(void *queue, int channel, unsigned short address,
                        unsigned char *buffer, int force);
static __inline int semantic_check_id_checksum(unsigned short *data,
                                      unsigned short *checksum,
                                      unsigned short *inverted_checksum) {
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
int __osCheckPackId(OSPfs *pfs, __OSPackId *pack_id) {
    unsigned short index[4];
    int result;
    unsigned short sum;
    unsigned short inverted_sum;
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
                               (unsigned char *)pack_id);
        if (result != 0) return result;
        semantic_check_id_checksum((unsigned short *)pack_id, &sum,
                                   &inverted_sum);
        if (pack_id->checksum == sum &&
            pack_id->inverted_checksum == inverted_sum) break;
    }
    if (i == 4) return 10;
    for (j = 0; j < 4; j++) {
        if (j != i) {
            result = __osContRamWrite(pfs->queue, pfs->channel, index[j],
                                   (unsigned char *)pack_id, 1);
            if (result != 0) return result;
        }
    }
    return 0;
}
