/* libultra: __osContAddressCrc, __osContDataCrc. One retail object (crc.o in the SDK archive). */
/* module: 0x80066640 0x800666F0 */
#include "offroad_names.h"

/*
 * __osContAddressCrc: 5-bit CRC (polynomial 0x15) of a Controller Pak address's
 * upper 11 bits, sent in the low bits of the address word.
 */
unsigned char __osContAddressCrc(unsigned short address) {
    unsigned char crc;
    unsigned char xorMask;
    int i;
    crc = 0;
    for (i = 0; i < 16; i++) {
        if (crc & 0x10) xorMask = 0x15;
        else xorMask = 0;
        crc <<= 1;
        crc |= (unsigned char)((address & 0x400) ? 1 : 0);
        address <<= 1;
        crc ^= xorMask;
    }
    return crc & 0x1f;
}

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
