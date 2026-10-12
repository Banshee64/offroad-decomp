/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    s32 value;
    s32 unk4[2];
    float unkC;
    float unk10;
    s32 unk14[6];
} Record80102288; /* 44 bytes */

extern s32 D_801001F4;
extern Record80102288 D_80102288[];
extern s32 func_800426E8(float, float);
extern void func_80004644(Record80102288 *);
extern void func_80005D58(void);

void func_80005778(void)
{
    D_80102288[D_801001F4].value = -func_800426E8(D_80102288[D_801001F4].unk10, D_80102288[D_801001F4].unkC);
    func_80004644(&D_80102288[D_801001F4]);
    func_80005D58();
}
