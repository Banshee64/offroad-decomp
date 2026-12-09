/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 gSpawnAllPlacements, gLow16Mask, gPlacementSkipByKind[], gObjFlagKnockable, gObjFlagHasTask;
extern u32 *TrackObjCreate(u32 *);
extern void ObjAddDormant(u32 *), PropApplyKnocked(u32 *), ObjStartBehavior(u32 *);

void TrackSpawnPlacements(u32 *cursor)
{
    u32 *description, *object;
    u32 flags, mask;
    u32 value;
    s32 remaining;
    u32 first;
    s32 second;
    first = *cursor++;
    if (first != 0) {
        remaining = (s32)(first - 1U);
        description = (u32 *)(unsigned long)*cursor++;
        if (remaining >= 0) {
            do {
                if (!gSpawnAllPlacements && gPlacementSkipByKind[description[3] & gLow16Mask]) {
                    cursor++;
                } else {
                    object = TrackObjCreate(description);
                    object[6] = *cursor;
                    object[8] = description[2];
                    object[7] = description[3];
                    first = description[4];
                    mask = gLow16Mask;
                    second = first;
                    first &= mask;
                    cursor++;
                    if (first != 0xffff) {
                        value = object[6];
                        first <<= 24;
                        second >>= 16;
                        first |= value & 0x00ff8000;
                        first >>= 16;
                        object[2] = first;
                        if (second >= 0) {
                            value = object[6];
                            second = (s32)((u32)second << 24);
                            first = (u32)second | (value & 0x00ff8000);
                            value = first >> 16;
                            object[4] = value;
                        }
                    }
                    ((float *)object)[12] = ((float *)description)[5];
                    ((float *)object)[13] = ((float *)description)[6];
                    ((float *)object)[14] = ((float *)description)[7];
                    object[15] = 0;
                    value = description[8];
                    object[17] = 0;
                    object[16] = value;
                    ObjAddDormant(object);
                    flags = object[5];
                    if (!(flags & 0x1000) && (flags & gObjFlagKnockable)) {
                        PropApplyKnocked(object);
                        flags = object[5];
                    }
                    if (flags & gObjFlagHasTask)
                        ObjStartBehavior(object);
                }
                description = (u32 *)(unsigned long)*cursor++;
            } while (--remaining >= 0);
        }
    }
}
