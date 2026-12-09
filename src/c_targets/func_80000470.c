/* kmc-flags: -g */
#include "offroad_types.h"
extern s32 *gCurPath;
extern s32 gPathDirection;
extern s32 gPathEdgeA;
extern s32 gPathEdgeB;

/* Select the record at +0x38 and copy its words 2/3 (swapped in mode 1). */
void PathSelectCurrent(u8 *object)
{
    s32 *record = *(s32 **)(object + 0x38);

    gCurPath = record;
    if (gPathDirection == 1) {
        gPathEdgeA = record[2];
        gPathEdgeB = record[3];
    } else {
        gPathEdgeA = record[3];
        gPathEdgeB = record[2];
    }
}
