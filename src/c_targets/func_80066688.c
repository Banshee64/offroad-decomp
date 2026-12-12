#include "offroad_names.h"
/* OFFROAD_TRAILING_ZERO_PADDING */
unsigned char __osContDataCrc(unsigned char *data) {
    unsigned char value;
    unsigned char mask;
    int i;
    int bit;
    value = 0;
    for (i = 0; i <= 32; i++, data++) {
        for (bit = 7; bit >= 0; bit--) {
            if (value & 0x80) mask = 0x85;
            else mask = 0;
            value <<= 1;
            if (i == 32) value &= -1;
            else value |= ((*data & (1 << bit)) ? 1 : 0);
            value ^= mask;
        }
    }
    return value;
}
