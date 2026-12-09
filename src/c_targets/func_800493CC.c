/* kmc-flags: -g */
#include "offroad_types.h"

/* Shared with func_80049210.c / func_800493CC.c (host tests include both). */
#ifndef TRACK_PLACEMENT_TYPES
#define TRACK_PLACEMENT_TYPES
/* One nine-word placement entry of a track or section description. */
typedef struct {
    u32 flags;
    u8 pad4[0x8 - 0x4];
    u32 progress;
    u32 kind;
    u32 refs;     /* low half: linked object index (0xFFFF none); high half: second, if >= 0 */
    float pos[3];
    u32 yaw;
} Placement;

typedef struct {
    u8 pad0[0x40];
    s32 count;
    Placement entries[0];
} PlacementSection;

typedef struct {
    u8 pad0[0x8];
    u32 unk8;     /* packed ID of the first linked object */
    u8 padC[0x10 - 0xC];
    u32 unk10;    /* packed ID of the second linked object */
    u32 flags;
    u32 tag;      /* (index << 24) | (section << 16) | 0x8000, or the stream's ID */
    u32 kind;
    u32 progress;
    u8 pad24[0x30 - 0x24];
    float pos[3];
    u32 angle[3];
} PlacedObject;

extern PlacedObject *TrackObjCreate(Placement *);
extern void ObjAddDormant(PlacedObject *), PropApplyKnocked(PlacedObject *), ObjStartBehavior(PlacedObject *);
#endif
extern u8 gSectionFlags[];
extern u32 gObjFlagPersistent, gLow16Mask, gObjFlagKnockable, gObjFlagHasTask;

/* Spawns the objects of a placement description (nine words per entry): marks the
   description used, then creates, links and registers each enabled entry. */
void TrackSpawnSection(PlacementSection *description, u32 id)
{
    Placement *entry;
    PlacedObject *object;
    s32 i;
    u32 tag;
    u32 link;
    s32 back;
    u32 value;
    u32 flags;

    gSectionFlags[id] |= 1;
    entry = description->entries;
    i = description->count - 1;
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
            object->unk8 = link;
            if (back >= 0) {
                back <<= 24;
                back |= tag;
                back = (u32)back >> 16;
                object->unk10 = back;
            }
        }
        object->pos[0] = entry->pos[0];
        object->pos[1] = entry->pos[1];
        object->pos[2] = entry->pos[2];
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
