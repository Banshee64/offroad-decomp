#include "offroad_names.h"
/* OFFROAD_TRAILING_ZERO_PADDING */
/* __osContDataCrc: 8-bit CRC (polynomial 0x85) of a 32-byte Controller Pak block. */
unsigned char __osContDataCrc(unsigned char *data) {
    unsigned char crc;
    unsigned char xorMask;
    int i;
    int bit;
    crc = 0;
    for (i = 0; i <= 32; i++, data++) {
        for (bit = 7; bit >= 0; bit--) {
            if (crc & 0x80) xorMask = 0x85;
            else xorMask = 0;
            crc <<= 1;
            if (i == 32) crc &= -1;
            else crc |= ((*data & (1 << bit)) ? 1 : 0);
            crc ^= xorMask;
        }
    }
    return crc;
}
