/* kmc-flags: -g */
#include "offroad_track.h"

/* Shared with TrackSpawnPlacements.c / TrackSpawnSection.c (host tests include both). */
#ifndef TRACK_PLACEMENT_TYPES
#define TRACK_PLACEMENT_TYPES
/* Placed objects: unk8 and unk10 hold the packed IDs of the first and second
   linked objects; tag is (index << 24) | (section << 16) | 0x8000, or the
   stream's ID. */
extern SceneObject *TrackObjCreate(TrackItem *);
extern void ObjAddDormant(SceneObject *), PropApplyKnocked(SceneObject *), ObjStartBehavior(SceneObject *);
#endif
extern u8 gSectionFlags[];
extern u32 gObjFlagPersistent, gLow16Mask, gObjFlagKnockable, gObjFlagHasTask;

/* Spawns the objects of a placement description (nine words per entry): marks the
   description used, then creates, links and registers each enabled entry. */
void TrackSpawnSection(TrackSectionData *description, u32 id)
{
    TrackItem *entry;
    SceneObject *object;
    s32 i;
    u32 tag;
    u32 link;
    s32 back;
    u32 value;
    u32 flags;

    gSectionFlags[id] |= 1;
    entry = description->items;
    i = description->itemCount - 1;
    tag = (id << 16) | 0x8000;
    for (; i >= 0; entry++, i--) {
        if (entry->flags & gObjFlagPersistent) continue;
        object = TrackObjCreate(entry);
        object->tag = tag | (i << 24);
        object->flags &= 0xDCFFFFFF;
        object->progress = entry->progress;
        object->kind = entry->kind;
        link = entry->refs;
        back = link;
        link &= gLow16Mask;
        if (link != 0xFFFF) {
            link <<= 24;
            link |= tag;
            back >>= 16;
            link >>= 16;
            object->slot = link;
            if (back >= 0) {
                back <<= 24;
                back |= tag;
                back = (u32)back >> 16;
                object->prevSlot = back;
            }
        }
        object->pos.x = entry->pos.x;
        object->pos.y = entry->pos.y;
        object->pos.z = entry->pos.z;
        object->angle[0] = 0;
        value = entry->yaw;
        object->angle[2] = 0;
        object->angle[1] = value;
        ObjAddDormant(object);
        flags = object->flags;
        if (!(flags & 0x1000) && (flags & gObjFlagKnockable)) {
            PropApplyKnocked(object);
            flags = object->flags;
        }
        if (flags & gObjFlagHasTask) ObjStartBehavior(object);
    }
}
