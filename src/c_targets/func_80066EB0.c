#include "offroad_names.h"
/* __osSumcalc: 16-bit sum of count bytes. */
unsigned short __osSumcalc(unsigned char *data, int count) {
    int i;
    unsigned int sum = 0;
    unsigned char *current = data;
    for (i = 0; i < count; i++) {
        sum += *current++;
        sum &= 0xffff;
    }
    return sum;
}
