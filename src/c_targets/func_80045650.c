/* kmc-flags: -g */
#include "offroad_object.h"

extern u32 gObjChildLinked[], gObjRelinkSkipMask, gObjFlagActive, gObjFlagPersistent;

/* Twin of ObjListRelink over the gObjChildLinked list, visiting only records with
   a gObjRelinkSkipMask bit. When both nodes are active and the second is nearer on
   axis, retail links the record into its own chain (unlike the twin).
   The labelled blocks follow retail's block order (shared link/deactivate
   tails reached from several tests). */
void ObjRelinkChildrenSel(s32 axis)
{
    SceneObject *record = (SceneObject *)gObjChildLinked;
    u32 select_mask = gObjRelinkSkipMask;
    u32 value;
    SceneObject *first;
    SceneObject *second;
    u32 bits;
    u32 mask;
    s32 secondKey;

again:
    value = (u32)record->listNext;
    if (!value) return;
    record = (SceneObject *)value;
    if (!(select_mask & record->flags)) goto again;
    value = record->slot;
    if (!(value & 0x80000000)) goto only_second;
    first = (SceneObject *)value;
    value = first->flags;
    bits = gObjFlagActive;
    if (value & bits) goto first_active;
    value = first->tag >> 16;
    if (record->flags & gObjFlagPersistent) record->slot = value;
    value = record->prevSlot;
    if (!(value & 0x80000000)) goto deactivate;
    first = (SceneObject *)value;
    value = first->flags;
    if (value & gObjFlagActive) goto link_first;
    bits = record->flags;
    value = first->tag >> 16;
    if (bits & gObjFlagPersistent) record->prevSlot = value;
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
    if (value & bits) goto choose;
    bits = record->flags;
    value = second->tag >> 16;
    if (bits & gObjFlagPersistent) record->prevSlot = value;
link_first:
    mask = gObjFlagActive;
    value = (u32)first->next;
    record->next = (SceneObject *)value;
    first->next = record;
    value = record->flags;
    value |= mask;
    record->flags = value;
    goto again;
choose:
    value = first->viewDepth[axis];
    secondKey = second->viewDepth[axis];
    if (secondKey >= (s32)value) goto link_first;
    record->prevSlot = (s32)first;
    first = record;
    record->slot = (s32)second;
    goto link_first;
only_second:
    value = record->prevSlot;
    if (!(value & 0x80000000)) goto deactivate;
    first = (SceneObject *)value;
    value = first->flags;
    if (value & gObjFlagActive) goto link_first;
    value = record->flags;
    if (!(value & gObjFlagPersistent)) goto deactivate;
    value = first->tag >> 16;
    record->prevSlot = value;
    goto deactivate;
}
