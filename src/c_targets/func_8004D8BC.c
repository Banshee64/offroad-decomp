/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
#include "offroad_os.h"
/* osPfsRepairId on a Controller Pak. */
s32 PakRepairId(OSPfs *pfs) {
    int result = osPfsRepairId(pfs);
    return result;
}
