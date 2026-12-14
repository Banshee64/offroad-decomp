/* kmc-flags: -g */
#include "offroad_object.h"
extern u32 gObjActiveList;

/* Walk the records after previous (listNext links) and resolve the packed IDs
   in slot and prevSlot to active objects (searching count of them). Records whose
   slot now holds a pointer (bit 31 set) move to destination's list. The
   window span is unused. The move passes the next link through value
   (retail keeps it in value's register), hence its casts. */
void ObjChildrenResolve(SceneObject *previous, SceneObject *destination, s32 count, s32 unused_span)
{
    SceneObject *record;
    SceneObject *object;
    u32 value;
    s32 remaining;
    u32 original;
    u32 sign;
    u32 pointer_bit;
    SceneObject *next;
    (void)unused_span;
    if (!previous->listNext) return;
    pointer_bit = 0x80000000U;
    do {
        record = previous->listNext;
        value = record->slot;
        original = value;
        value <<= 16;
        sign = original >> 31;
        sign ^= 1;
        original = original != 0;
        sign &= original;
        value |= 0x8000;
        if (sign) {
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
        sign = original >> 31;
        sign ^= 1;
        original = original != 0;
        sign &= original;
        value |= 0x8000;
        if (sign) {
            object = (SceneObject *)&gObjActiveList;
            for (remaining = count - 1; remaining >= 0; remaining--) {
                object = object->next;
                if (object->tag == value) {
                    record->prevSlot = (s32)object;
                    break;
                }
            }
            if (remaining < 0) {
                previous = record;
                continue;
            }
        }
        value = record->slot;
        sign = value & pointer_bit;
        if (!sign) {
            previous = record;
            continue;
        }
        value = (u32)record->listNext;
        next = destination->listNext;
        previous->listNext = (SceneObject *)value;
        record->listNext = next;
        destination->listNext = record;
    } while (previous->listNext);
}
