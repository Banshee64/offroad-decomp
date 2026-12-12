#include "offroad_names.h"
int __osIdCheckSum(unsigned short *data, unsigned short *checksum,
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
