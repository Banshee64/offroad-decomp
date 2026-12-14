/* kmc-flags: -g */
#include "offroad_types.h"

extern u32 gObjChildLinked[], gObjRelinkSkipMask, gObjFlagActive, gObjFlagPersistent;

/* Twin of ObjListRelink over the gObjChildLinked list, visiting only records with
   a gObjRelinkSkipMask bit. When both nodes are active and the second is nearer on
   axis, retail links the record into its own chain (unlike the twin). */
void ObjRelinkChildrenSel(s32 axis)
{
    u32 *record = gObjChildLinked;
    u32 select_mask = gObjRelinkSkipMask;
    u32 value;
    u32 *first;
    u32 *second;
    u32 bits;
    u32 mask;
    s32 secondKey;

again:
    value = record[1];
    if (!value) return;
    record = (u32 *)(unsigned long)value;
    if (!(select_mask & record[5])) goto again;
    value = record[2];
    if (!(value & 0x80000000)) goto only_second;
    first = (u32 *)(unsigned long)value;
    value = first[5];
    bits = gObjFlagActive;
    if (value & bits) goto first_active;
    value = first[6] >> 16;
    if (record[5] & gObjFlagPersistent) record[2] = value;
    value = record[4];
    if (!(value & 0x80000000)) goto deactivate;
    first = (u32 *)(unsigned long)value;
    value = first[5];
    if (value & gObjFlagActive) goto link_first;
    bits = record[5];
    value = first[6] >> 16;
    if (bits & gObjFlagPersistent) record[4] = value;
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
    if (value & bits) goto choose;
    bits = record[5];
    value = second[6] >> 16;
    if (bits & gObjFlagPersistent) record[4] = value;
link_first:
    mask = gObjFlagActive;
    value = first[0];
    record[0] = value;
    first[0] = (u32)(unsigned long)record;
    value = record[5];
    value |= mask;
    record[5] = value;
    goto again;
choose:
    value = first[10 + axis];
    secondKey = second[10 + axis];
    if (secondKey >= (s32)value) goto link_first;
    record[4] = (u32)(unsigned long)first;
    first = record;
    record[2] = (u32)(unsigned long)second;
    goto link_first;
only_second:
    value = record[4];
    if (!(value & 0x80000000)) goto deactivate;
    first = (u32 *)(unsigned long)value;
    value = first[5];
    if (value & gObjFlagActive) goto link_first;
    value = record[5];
    if (!(value & gObjFlagPersistent)) goto deactivate;
    value = first[6] >> 16;
    record[4] = value;
    goto deactivate;
}
