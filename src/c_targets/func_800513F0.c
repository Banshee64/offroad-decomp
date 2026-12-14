/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_types.h"

extern s32 gSeqStartedFlag; /* set once here, never read */

/* No callers: sets gSeqStartedFlag (next to gSeqInitialized and gSeqOpened, never
 * read) to 1 once. */
void func_800513F0(void) {
    if (gSeqStartedFlag == 0) {
        gSeqStartedFlag = 1;
    }
}
