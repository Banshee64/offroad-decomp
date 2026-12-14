/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
extern int osPfsRepairId(void *);
/* osPfsRepairId on a Controller Pak. */
int PakRepairId(void *pfs) {
    int result = osPfsRepairId(pfs);
    return result;
}
