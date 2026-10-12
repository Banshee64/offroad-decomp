/* kmc-flags: -g */
#include "offroad_types.h"
extern s32 *D_801038B0;
extern s32 D_801067A4;
extern s32 D_80095780;
extern s32 D_8009040C;

/* Select the record at +0x38 and copy its words 2/3 (swapped in mode 1). */
void func_80000470(u8 *object)
{
    s32 *record = *(s32 **)(object + 0x38);

    D_801038B0 = record;
    if (D_801067A4 == 1) {
        D_80095780 = record[2];
        D_8009040C = record[3];
    } else {
        D_80095780 = record[3];
        D_8009040C = record[2];
    }
}
