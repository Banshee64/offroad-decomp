/* kmc-flags: -g */
#include "offroad_types.h"

extern u32 gObjFlagActive, gObjFlagPersistent;

/* Resolve the two link fields of each record after record (skipping records
   whose flags hit skip_mask). A link with bit 31 set is a pointer to a node;
   an inactive node is replaced by its 16-bit index (when the record's
   gObjFlagPersistent bit allows it). The record is then linked into the first active
   node's chain and marked active, or marked inactive. When both nodes are
   active, the one nearer on axis comes first. */
void ObjListRelink(u32 skip_mask, u32 *record, s32 axis)
{
    u32 value;
    u32 *first;
    u32 *second;
    u32 flags;
    u32 active_mask;
    u32 mask;
    s32 secondKey;

again:
    value = record[1];
    if (!value) return;
    record = (u32 *)(unsigned long)value;
    flags = record[5];
    if (flags & skip_mask) goto again;
    value = record[2];
    if (!(value & 0x80000000)) goto only_second;
    first = (u32 *)(unsigned long)value;
    value = first[5];
    active_mask = gObjFlagActive;
    if (value & active_mask) goto first_active;
    value = first[6] >> 16;
    if (flags & gObjFlagPersistent) record[2] = value;
    value = record[4];
    if (!(value & 0x80000000)) goto deactivate;
    first = (u32 *)(unsigned long)value;
    value = first[5];
    if (value & gObjFlagActive) goto link_first;
    value = first[6] >> 16;
    if (record[5] & gObjFlagPersistent) record[4] = value;
deactivate:
    mask = gObjFlagActive;
    value = record[5];
    value &= ~mask;
    record[5] = value;
    goto again;
first_active:
    value = record[4];
    if (!(value & 0x80000000)) goto link_first;
    second = (u32 *)(unsigned long)value;
    value = second[5];
    if (value & active_mask) goto choose;
    value = second[6] >> 16;
    if (flags & gObjFlagPersistent) record[4] = value;
link_first:
    mask = gObjFlagActive;
    value = first[0];
    record[0] = value;
    first[0] = (u32)(unsigned long)record;
    value = record[5];
    value |= mask;
    record[5] = value;
    goto again;
only_second:
    value = record[4];
    if (!(value & 0x80000000)) goto deactivate;
    first = (u32 *)(unsigned long)value;
    value = first[5];
    if (value & gObjFlagActive) goto link_first;
    if (!(flags & gObjFlagPersistent)) goto deactivate;
    value = first[6] >> 16;
    record[4] = value;
    goto deactivate;
choose:
    value = first[10 + axis];
    secondKey = second[10 + axis];
    if (secondKey >= (s32)value) goto link_first;
    record[4] = (u32)(unsigned long)first;
    first = second;
    record[2] = (u32)(unsigned long)first;
    goto link_first;
}
