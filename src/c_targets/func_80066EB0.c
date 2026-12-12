#include "offroad_names.h"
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
