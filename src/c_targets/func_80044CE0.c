/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 gObjFlagActive, gObjActiveList;
extern s32 gTrackSectionCount, gWindowBackEndId[];

/* The caller supplies a wrapped spatial-record ID span, not elapsed time.
   Resolve each in-window record's two packed IDs (fields 2 and 4) to objects. */
void ObjListResolveIds(u32 *record, s32 count, s32 window_span, s32 index)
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
    } while (flags & gObjFlagActive);
    wrapped = value + gTrackSectionCount - gWindowBackEndId[index];
    value -= gWindowBackEndId[index];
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
        object = &gObjActiveList;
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
        other = &gObjActiveList;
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
