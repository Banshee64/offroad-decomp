#include "offroad_names.h"
unsigned char __osContAddressCrc(unsigned short address) {
    unsigned char value;
    unsigned char mask;
    int i;
    value = 0;
    for (i = 0; i < 16; i++) {
        if (value & 0x10) mask = 0x15;
        else mask = 0;
        value <<= 1;
        value |= (unsigned char)((address & 0x400) ? 1 : 0);
        address <<= 1;
        value ^= mask;
    }
    return value & 0x1f;
}
