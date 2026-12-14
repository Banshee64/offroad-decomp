/* kmc-flags: -g */
#include "offroad_types.h"

/* Four words that are only ever cleared, here (no C code reads them). */
extern s32 D_80100128;
extern s32 D_800959AC;
extern s32 D_800963CC;
extern s32 D_8010224C;

/* Reset the four process-wide runtime flags for this subsystem. */
void BootClearWriteOnlyFlags(void)
{
    D_80100128 = 0;
    D_800959AC = 0;
    D_800963CC = 0;
    D_8010224C = 0;
}
