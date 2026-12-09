/* kmc-flags: -g */
#include "offroad_types.h"
extern int func_8005F960(void *, int, void *), func_8005FD30(void *, int *);
void PakReadDirectory(void *device_arg, u8 *records_arg, int *results_arg, int *count_arg) {
    void *device;
    u8 *records;
    int *results, *count, i;
    device = device_arg;
    count = count_arg;
    i = 0;
    results = results_arg;
    records = records_arg;
    for (; i < 16; i++) {
        *results++ = func_8005F960(device, i, records);
        records += 32;
    }
    if (func_8005FD30(device, count)) *count = 0;
}
