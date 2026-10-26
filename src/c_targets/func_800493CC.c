/* kmc-flags: -g */
#include "offroad_types.h"
extern u8 D_80105DA8[];
extern u32 D_8007F964, D_8007F954, D_8007F980, D_8007F96C;
extern u32 *func_80049568(u32 *);
extern void func_80044A50(u32 *), func_80049620(u32 *), func_80028460(u32 *);

/* Spawns the objects of a placement description (nine words per entry): marks the
   description used, then creates, links and registers each enabled entry. */
void func_800493CC(u32 *description, u32 id)
{
    u32 *entry;
    u32 *object;
    s32 i;
    u32 tag;
    u32 link;
    s32 back;
    u32 value;
    u32 flags;

    D_80105DA8[id] |= 1;
    entry = description + 17;
    i = description[16] - 1;
    tag = (id << 16) | 0x8000;
    for (; i >= 0; entry += 9, i--) {
        if (entry[0] & D_8007F964) continue;
        object = func_80049568(entry);
        object[6] = tag | (i << 24);
        object[5] &= 0xDCFFFFFF;
        object[8] = entry[2];
        object[7] = entry[3];
        link = entry[4];
        back = link;
        link &= D_8007F954;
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
        func_80044A50(object);
        flags = object[5];
        if (!(flags & 0x1000) && (flags & D_8007F980)) {
            func_80049620(object);
            flags = object[5];
        }
        if (flags & D_8007F96C) func_80028460(object);
    }
}
