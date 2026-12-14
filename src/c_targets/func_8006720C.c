#include "offroad_names.h"
#include "offroad_os.h"
extern int __osPfsSelectBank(OSPfs *pfs);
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
