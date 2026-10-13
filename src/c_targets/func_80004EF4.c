/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    s32 value;
    s32 unk4;
    s32 unk8;
    float unkC;
    float unk10;
    float unk14[6];
} Record80102288; /* 44 bytes */

extern s32 D_801001F4;
extern s32 D_8010227C[];
extern Record80102288 D_80102288[];
extern Record80102288 *D_8006C5B8[];
extern void func_80006228(Record80102288 *);
extern void func_80006078(Record80102288 *, s32);
extern void func_80004644(Record80102288 *);
extern void func_80005D58(void);

/* Apply the current player's mode: modes 1 and 2 use func_80006228, anything
   else func_80006078(..., 1); then refresh the player's record. */
void func_80004EF4(void)
{
    switch (D_8010227C[D_801001F4]) {
    case 1:
    case 2:
        func_80006228(D_8006C5B8[D_8010227C[D_801001F4]]);
        break;
    default:
        func_80006078(D_8006C5B8[D_8010227C[D_801001F4]], 1);
        break;
    }
    func_80004644(&D_80102288[D_801001F4]);
    func_80005D58();
}
