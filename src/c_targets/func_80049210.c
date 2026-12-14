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
extern u32 gSpawnAllPlacements, gLow16Mask, gPlacementSkipByKind[], gObjFlagKnockable, gObjFlagHasTask;

/* Spawn a placement list {count, then item, tag pairs}: create each object
   (unless its kind is skipped), copy tag, progress, kind, the linked IDs from
   item->refs, position and yaw, add it to the dormant list, apply the knocked
   state and start its behaviour. */
void TrackSpawnPlacements(u32 *cursor)
{
    TrackItem *description;
    SceneObject *object;
    u32 flags, mask;
    u32 value;
    s32 remaining;
    u32 first;
    s32 second;
    first = *cursor++;
    if (first != 0) {
        remaining = (s32)(first - 1U);
        description = (TrackItem *)(unsigned long)*cursor++;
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
                    object->pos.x = description->pos.x;
                    object->pos.y = description->pos.y;
                    object->pos.z = description->pos.z;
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
                description = (TrackItem *)(unsigned long)*cursor++;
            } while (--remaining >= 0);
        }
    }
}
