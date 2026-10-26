/* kmc-flags: -g */
#include "offroad_types.h"

extern void func_80004160(void), func_800440E8(s32, s32);
extern void func_80044300(void), func_800489A8(void);
extern void func_80042BD8(u8 *, u8 *, u8 *);
extern void func_80049210(u32), func_800489CC(void);
extern u32 func_80045020(s32);
extern void func_80044C14(u32, s32), func_80045124(s32);
extern u8 *D_80100100;
extern u32 D_80096338, D_80103AFC;
extern s32 D_800969B0, D_80102058;
extern u32 *D_80102060;
extern u32 D_801001AC[], D_801001BC[], D_800CF60C[], D_8010389C[];
extern u32 D_8012C368[], D_80103AD8[], D_8009713C[], D_80096A48[];
extern u32 D_80101F90[], D_800D5520[];

void func_800487FC(u32 *state, s32 slot)
{
    s32 i, j;
    u32 base, value;

    func_80004160();
    func_800440E8(0xA00, 0xA00);
    func_80044300();
    func_800489A8();
    func_80042BD8(D_80100100, D_80100100 + 0x3C, D_80100100 + 0xC);
    base = state[3];
    value = base + ((u32)slot << 4);
    D_80103AFC = base;
    for (i = 0; i < 2; i++) {
        D_801001AC[i] = 0;
        D_801001BC[i] = 0;
        D_800CF60C[i] = slot;
        D_8010389C[i] = slot;
        D_8012C368[i] = slot;
        D_80103AD8[i] = value;
        D_8009713C[i] = value;
        D_80096A48[i] = value;
    }
    for (j = 0; j < D_800969B0 >> 5; j++)
        D_80101F90[j] = 0;
    for (j = 0; j <= D_80102058; j++)
        D_800D5520[j] = D_80102060[j];
    func_80049210(D_80096338);
    func_800489CC();
    func_80044C14(func_80045020(0), 0);
    func_80045124(0);
}
