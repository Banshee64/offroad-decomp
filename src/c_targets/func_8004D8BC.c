/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
extern int osPfsRepairId(void *);
int PakRepairId(void *a) {
    int result = osPfsRepairId(a);
    return result;
}
