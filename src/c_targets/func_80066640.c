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
