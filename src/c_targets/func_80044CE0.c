/* kmc-flags: -g */
#include "offroad_types.h"

/* Words that hold either a packed object ID or, once resolved, an object
   address are u32: the code stores and tests both forms. */
typedef struct {
    u32 next;     /* active-list link */
    u32 listNext; /* spatial-record list link */
    u32 unk8;     /* packed object ID, replaced by the object's address */
    u8 padC[0x10 - 0xC];
    u32 unk10;    /* packed object ID, replaced by the object's address */
    u32 flags;
    union {
        u32 tag;  /* (index << 24) | (section << 16) | 0x8000 */
        struct {
            u8 unk18;
            u8 section;
        } bytes;
    } id;
} SceneObject;

extern u32 gObjFlagActive, gObjActiveList;
extern s32 gTrackSectionCount, gWindowBackEndId[];

/* The caller supplies a wrapped spatial-record ID span, not elapsed time.
   Resolve each in-window record's two packed IDs (unk8 and unk10) to objects. */
void ObjListResolveIds(SceneObject *record, s32 count, s32 window_span, s32 index)
{
    SceneObject *object;
    SceneObject *other;
    s32 remaining;
    u32 value;
    u32 wrapped;
    u32 original;
    u32 flags;

next:
    do {
        value = record->listNext;
        if (!value) {
            return;
        }
        record = (SceneObject *)(unsigned long)value;
        flags = record->flags;
        value = record->id.bytes.section;
    } while (flags & gObjFlagActive);
    wrapped = value + gTrackSectionCount - gWindowBackEndId[index];
    value -= gWindowBackEndId[index];
    if ((s32)value < 0) {
        value = wrapped;
    }
    if (window_span < (s32)value) {
        goto next;
    }
    value = record->unk8;
    original = value;
    value <<= 16;
    value |= 0x8000;
    if ((s32)original >= 0) {
        object = (SceneObject *)&gObjActiveList;
        for (remaining = count - 1; remaining >= 0; remaining--) {
            object = (SceneObject *)(unsigned long)object->next;
            if (object->id.tag == value) {
                record->unk8 = (u32)(unsigned long)object;
                break;
            }
        }
    }

    value = record->unk10;
    original = value;
    value <<= 16;
    value |= 0x8000;
    if ((s32)original >= 0) {
        other = (SceneObject *)&gObjActiveList;
        for (remaining = count - 1; remaining >= 0; remaining--) {
            other = (SceneObject *)(unsigned long)other->next;
            if (other->id.tag == value) {
                record->unk10 = (u32)(unsigned long)other;
                break;
            }
        }
    }

    goto next;
}
