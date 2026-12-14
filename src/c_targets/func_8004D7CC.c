/* kmc-flags: -g */
#include "offroad_types.h"
extern int osPfsFileState(void *, int, void *), osPfsFreeBlocks(void *, int *);
/* Read the 16 note states of a pak (32-byte records, one result each) and its
   free block count (0 if that fails). */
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
        *results++ = osPfsFileState(device, i, records);
        records += 32;
    }
    if (osPfsFreeBlocks(device, count)) *count = 0;
}
