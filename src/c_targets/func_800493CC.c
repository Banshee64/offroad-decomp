/* kmc-flags: -g */
#include "offroad_types.h"
extern u8 gSectionFlags[];
extern u32 gObjFlagPersistent, gLow16Mask, gObjFlagKnockable, gObjFlagHasTask;
extern u32 *TrackObjCreate(u32 *);
extern void ObjAddDormant(u32 *), PropApplyKnocked(u32 *), ObjStartBehavior(u32 *);

/* Spawns the objects of a placement description (nine words per entry): marks the
   description used, then creates, links and registers each enabled entry. */
void TrackSpawnSection(u32 *description, u32 id)
{
    u32 *entry;
    u32 *object;
    s32 i;
    u32 tag;
    u32 link;
    s32 back;
    u32 value;
    u32 flags;

    gSectionFlags[id] |= 1;
    entry = description + 17;
    i = description[16] - 1;
    tag = (id << 16) | 0x8000;
    for (; i >= 0; entry += 9, i--) {
        if (entry[0] & gObjFlagPersistent) continue;
        object = TrackObjCreate(entry);
        object[6] = tag | (i << 24);
        object[5] &= 0xDCFFFFFF;
        object[8] = entry[2];
        object[7] = entry[3];
        link = entry[4];
        back = link;
        link &= gLow16Mask;
        if (link != 0xFFFF) {
            link <<= 24;
            link |= tag;
            back >>= 16;
            link >>= 16;
            object[2] = link;
            if (back >= 0) {
                back <<= 24;
                back |= tag;
                back = (u32)back >> 16;
                object[4] = back;
            }
        }
        ((float *)object)[12] = ((float *)entry)[5];
        ((float *)object)[13] = ((float *)entry)[6];
        ((float *)object)[14] = ((float *)entry)[7];
        object[15] = 0;
        value = entry[8];
        object[17] = 0;
        object[16] = value;
        ObjAddDormant(object);
        flags = object[5];
        if (!(flags & 0x1000) && (flags & gObjFlagKnockable)) {
            PropApplyKnocked(object);
            flags = object[5];
        }
        if (flags & gObjFlagHasTask) ObjStartBehavior(object);
    }
}
