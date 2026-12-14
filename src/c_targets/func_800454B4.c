/* kmc-flags: -g */
#include "offroad_object.h"

extern u32 gObjFlagActive, gObjFlagPersistent;

/* Resolve the two link fields of each record after record (skipping records
   whose flags hit skip_mask). A link with bit 31 set is a pointer to a node;
   an inactive node is replaced by its 16-bit index (when the record's
   gObjFlagPersistent bit allows it). The record is then linked into the first active
   node's chain and marked active, or marked inactive. When both nodes are
   active, the one nearer on axis comes first.
   The labelled blocks follow retail's block order (shared link/deactivate
   tails reached from several tests). */
void ObjListRelink(u32 skip_mask, SceneObject *record, s32 axis)
{
    u32 value;
    SceneObject *first;
    SceneObject *second;
    u32 flags;
    u32 active_mask;
    u32 mask;
    s32 secondKey;

again:
    value = (u32)record->listNext;
    if (!value) return;
    record = (SceneObject *)value;
    flags = record->flags;
    if (flags & skip_mask) goto again;
    value = record->slot;
    if (!(value & 0x80000000)) goto only_second;
    first = (SceneObject *)value;
    value = first->flags;
    active_mask = gObjFlagActive;
    if (value & active_mask) goto first_active;
    value = first->tag >> 16;
    if (flags & gObjFlagPersistent) record->slot = value;
    value = record->prevSlot;
    if (!(value & 0x80000000)) goto deactivate;
    first = (SceneObject *)value;
    value = first->flags;
    if (value & gObjFlagActive) goto link_first;
    value = first->tag >> 16;
    if (record->flags & gObjFlagPersistent) record->prevSlot = value;
deactivate:
    mask = gObjFlagActive;
    value = record->flags;
    value &= ~mask;
    record->flags = value;
    goto again;
first_active:
    value = record->prevSlot;
    if (!(value & 0x80000000)) goto link_first;
    second = (SceneObject *)value;
    value = second->flags;
    if (value & active_mask) goto choose;
    value = second->tag >> 16;
    if (flags & gObjFlagPersistent) record->prevSlot = value;
link_first:
    mask = gObjFlagActive;
    value = (u32)first->next;
    record->next = (SceneObject *)value;
    first->next = record;
    value = record->flags;
    value |= mask;
    record->flags = value;
    goto again;
only_second:
    value = record->prevSlot;
    if (!(value & 0x80000000)) goto deactivate;
    first = (SceneObject *)value;
    value = first->flags;
    if (value & gObjFlagActive) goto link_first;
    if (!(flags & gObjFlagPersistent)) goto deactivate;
    value = first->tag >> 16;
    record->prevSlot = value;
    goto deactivate;
choose:
    value = first->viewDepth[axis];
    secondKey = second->viewDepth[axis];
    if (secondKey >= (s32)value) goto link_first;
    record->prevSlot = (s32)first;
    first = second;
    record->slot = (s32)first;
    goto link_first;
}
