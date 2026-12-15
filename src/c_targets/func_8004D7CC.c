/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_os.h"
/* Read the 16 note states of a pak (one record and one result each) and its
   free block count (0 if that fails). */
void PakReadDirectory(OSPfs *device_arg, OSPfsState *records_arg, int *results_arg, int *count_arg) {
    OSPfs *device;
    OSPfsState *records;
    int *results, *count, i;
    device = device_arg;
    count = count_arg;
    i = 0;
    results = results_arg;
    records = records_arg;
    for (; i < 16; i++) {
        *results++ = osPfsFileState(device, i, records);
        records++;
    }
    if (osPfsFreeBlocks(device, count)) *count = 0;
}
