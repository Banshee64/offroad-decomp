/* kmc-flags: -g */
#include "offroad_scene.h"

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

/* Placed objects: unk8 and unk10 hold the packed IDs of the first and second
   linked objects; tag is (index << 24) | (section << 16) | 0x8000, or the
   stream's ID. */
extern SceneObject *TrackObjCreate(Placement *);
extern void ObjAddDormant(SceneObject *), PropApplyKnocked(SceneObject *), ObjStartBehavior(SceneObject *);
#endif
extern u32 gSpawnAllPlacements, gLow16Mask, gPlacementSkipByKind[], gObjFlagKnockable, gObjFlagHasTask;

void TrackSpawnPlacements(u32 *cursor)
{
    Placement *description;
    SceneObject *object;
    u32 flags, mask;
    u32 value;
    s32 remaining;
    u32 first;
    s32 second;
    first = *cursor++;
    if (first != 0) {
        remaining = (s32)(first - 1U);
        description = (Placement *)(unsigned long)*cursor++;
        if (remaining >= 0) {
            do {
                if (!gSpawnAllPlacements && gPlacementSkipByKind[description->kind & gLow16Mask]) {
                    cursor++;
                } else {
                    object = TrackObjCreate(description);
                    object->tag = *cursor;
                    object->progress = description->progress;
                    object->kind = description->kind;
                    first = description->refs;
                    mask = gLow16Mask;
                    second = first;
                    first &= mask;
                    cursor++;
                    if (first != 0xffff) {
                        value = object->tag;
                        first <<= 24;
                        second >>= 16;
                        first |= value & 0x00ff8000;
                        first >>= 16;
                        object->slot = first;
                        if (second >= 0) {
                            value = object->tag;
                            second = (s32)((u32)second << 24);
                            first = (u32)second | (value & 0x00ff8000);
                            value = first >> 16;
                            object->prevSlot = value;
                        }
                    }
                    object->pos.x = description->pos[0];
                    object->pos.y = description->pos[1];
                    object->pos.z = description->pos[2];
                    object->angle[0] = 0;
                    value = description->yaw;
                    object->angle[2] = 0;
                    object->angle[1] = value;
                    ObjAddDormant(object);
                    flags = object->flags;
                    if (!(flags & 0x1000) && (flags & gObjFlagKnockable)) {
                        PropApplyKnocked(object);
                        flags = object->flags;
                    }
                    if (flags & gObjFlagHasTask)
                        ObjStartBehavior(object);
                }
                description = (Placement *)(unsigned long)*cursor++;
            } while (--remaining >= 0);
        }
    }
}
