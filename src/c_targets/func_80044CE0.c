/* kmc-flags: -g */
#include "offroad_object.h"

/* slot and prevSlot hold a packed object ID ((index << 16) | 0x8000 once
   shifted, negative for none) until this pass replaces it with the object's
   address; the code stores and tests both forms. */
extern u32 gObjFlagActive, gObjActiveList;
extern s32 gTrackSectionCount, gWindowBackEndId[];

/* The caller supplies a wrapped spatial-record ID span, not elapsed time.
   Resolve each in-window record's two packed IDs (slot and prevSlot) to objects. */
void ObjListResolveIds(SceneObject *record, s32 count, s32 window_span, s32 index)
{
    SceneObject *object;
    SceneObject *other;
    s32 remaining;
    u32 value;
    u32 wrapped;
    u32 original;
    u32 flags;

next: /* goto loop: as a for loop with continue the block layout changes */
    do {
        value = (u32)record->listNext;
        if (!value) {
            return;
        }
        record = (SceneObject *)(unsigned long)value;
        flags = record->flags;
        value = OBJ_SECTION(record);
    } while (flags & gObjFlagActive);
    wrapped = value + gTrackSectionCount - gWindowBackEndId[index];
    value -= gWindowBackEndId[index];
    if ((s32)value < 0) {
        value = wrapped;
    }
    if (window_span < (s32)value) {
        goto next;
    }
    value = record->slot;
    original = value;
    value <<= 16;
    value |= 0x8000;
    if ((s32)original >= 0) {
        object = (SceneObject *)&gObjActiveList;
        for (remaining = count - 1; remaining >= 0; remaining--) {
            object = object->next;
            if (object->tag == value) {
                record->slot = (s32)object;
                break;
            }
        }
    }

    value = record->prevSlot;
    original = value;
    value <<= 16;
    value |= 0x8000;
    if ((s32)original >= 0) {
        other = (SceneObject *)&gObjActiveList;
        for (remaining = count - 1; remaining >= 0; remaining--) {
            other = other->next;
            if (other->tag == value) {
                record->prevSlot = (s32)other;
                break;
            }
        }
    }

    goto next;
}
