/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 D_8007F95C, D_8012C270;
extern s32 D_80102058, D_8010389C[];

/* The caller supplies a wrapped spatial-record ID span, not elapsed time.
   Resolve each in-window record's two packed IDs (fields 2 and 4) to objects. */
void func_80044CE0(u32 *record, s32 count, s32 window_span, s32 index)
{
    u32 *object;
    u32 *other;
    s32 remaining;
    u32 value;
    u32 wrapped;
    u32 original;
    u32 flags;

next:
    do {
        value = record[1];
        if (!value) {
            return;
        }
        record = (u32 *)(unsigned long)value;
        flags = record[5];
        value = ((u8 *)record)[0x19];
    } while (flags & D_8007F95C);
    wrapped = value + D_80102058 - D_8010389C[index];
    value -= D_8010389C[index];
    if ((s32)value < 0) {
        value = wrapped;
    }
    if (window_span < (s32)value) {
        goto next;
    }
    value = record[2];
    original = value;
    value <<= 16;
    value |= 0x8000;
    if ((s32)original >= 0) {
        object = &D_8012C270;
        for (remaining = count - 1; remaining >= 0; remaining--) {
            object = (u32 *)(unsigned long)object[0];
            if (object[6] == value) {
                record[2] = (u32)(unsigned long)object;
                break;
            }
        }
    }

    value = record[4];
    original = value;
    value <<= 16;
    value |= 0x8000;
    if ((s32)original >= 0) {
        other = &D_8012C270;
        for (remaining = count - 1; remaining >= 0; remaining--) {
            other = (u32 *)(unsigned long)other[0];
            if (other[6] == value) {
                record[4] = (u32)(unsigned long)other;
                break;
            }
        }
    }

    goto next;
}
