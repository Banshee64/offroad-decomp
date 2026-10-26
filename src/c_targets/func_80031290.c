/* kmc-flags: -g */
#include "offroad_types.h"
extern s32 D_80101B1C;
extern u32 D_80103BF0[], D_8007F974;
extern u32 *D_80096A50[];
extern void func_80044894(u32 *);

/* Resets every racer: clears its object state and the four lap-split slots. */
void func_80031290(void)
{
    s32 i;
    u32 *record;
    u32 *object;

    for (i = 0; i < D_80101B1C; i++) {
        object = D_80096A50[i];
        record = &D_80103BF0[i * 189];
        object[2] = 0;
        object[8] = 0;
        object[5] &= ~D_8007F974;
        record[0x178 / 4] = -1;
        record[0x16C / 4] = 0; record[0x170 / 4] = 0;
        record[0x1E0 / 4] = -1;
        record[0x1D4 / 4] = 0; record[0x1D8 / 4] = 0;
        record[0x248 / 4] = -1;
        record[0x23C / 4] = 0; record[0x240 / 4] = 0;
        record[0x2B0 / 4] = -1;
        record[0x2A4 / 4] = 0; record[0x2A8 / 4] = 0;
        record[0] = 0;
        func_80044894(object);
    }
}
