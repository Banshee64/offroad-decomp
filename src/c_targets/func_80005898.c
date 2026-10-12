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
extern u8 D_8006C5A8[];
extern Record80102288 D_80094A08[];
extern Record80102288 D_80102288[];
extern float D_801033F0[];
extern void func_80004C50(void *);
extern void func_80004644(Record80102288 *);

void func_80005898(void)
{
    func_80004C50(D_8006C5A8);
    D_80102288[D_801001F4] = D_80094A08[D_801001F4];
    func_80004644(&D_80102288[D_801001F4]);
    D_801033F0[D_801001F4] = D_80102288[D_801001F4].unk10 + 9000.0f;
}
