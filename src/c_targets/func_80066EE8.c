#include "offroad_names.h"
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
