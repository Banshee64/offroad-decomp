/* Parked non-matching draft (2026-10-12): asm_diff penalty 1450.
 * See notes/cmatch/m2c-g-sweep-20261012.md for what is known. */
/* kmc-flags: -g */
#include "offroad_types.h"
extern s32 *D_8006E654;
extern u32 *D_80096350[];
extern u32 *D_800D5508[];
extern u16 D_80102208;
extern s32 D_80096A78;
extern s32 D_801067A8;
extern u8 D_801E36B8[];
extern u32 *func_80044510(s32);
extern void func_80044894(u32 *, u8 *, s32, s32);

/* Create the marker object for slot (from template 3 - slot), attached to
   source; positioned 64 units above the source's reference point. */
void func_8003C6DC(s32 slot, u32 *source)
{
    u32 *object = func_80044510(D_8006E654[3 - slot]);

    if (object != 0) {
        u32 *owner;
        u16 serial;

        D_80096350[slot] = object;
        D_800D5508[slot] = source;
        owner = (u32 *)source[4];
        object[5] |= 0x4006;
        serial = D_80102208;
        object[6] = (serial << 16) | 0x1000;
        ((float *)object)[12] = ((float *)owner)[12];
        {
            float y = ((float *)owner)[13] + ((float *)owner[21])[5];

            y += 64.0f;
            ((float *)object)[13] = y;
        }
        D_80102208 = serial + 1;
        object[15] = 0;
        object[17] = 0;
        object[18] = (u32)D_801E36B8;
        object[19] = D_80096A78;
        object[20] = D_801067A8;
        object[2] = (u32)owner;
        ((float *)object)[14] = ((float *)owner)[14];
        func_80044894(object, (u8 *)owner, D_80096A78, D_801067A8);
    }
}
