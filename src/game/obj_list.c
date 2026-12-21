/* Object pool and object lists: allocation, linking, id resolution,
 * activation by distance, sorting and relinking (0x80044300-0x80045940).
 * One retail object: a pad word follows it, and no function end inside it
 * both ends on a 16-byte boundary and breaks the subject. */
/* module: 0x80044300 0x80045940 */
/* kmc-flags: -g */
#include "offroad_scene.h"
#include "offroad_object.h"
#include "offroad_types.h"
#include "offroad_names.h"
#include "offroad_scheduler_matching.h"
#include "offroad_draw.h"
#include "offroad_race.h"
#include "offroad_racer.h"

extern SceneObject *gObjPool, *gObjActiveSentinel;
extern SceneObject *gObjActiveSentinelPtr; /* set to gObjActiveSentinel here; no other C reference */
extern SceneObject **gObjFreeListPtr;
extern u32 gObjSortEnabled, gObjPersistentListHead;
extern u32 gObjList100[], gObjList200[];
extern u32 gObjList2000[], gObjList4000[], gWheelEulerAngle2;
extern u32 gObjListUnusedWords[16]; /* gObjListUnusedWords: only cleared here */
extern float gVertFarLimit, gObjFarLimit, gObjFarLimitCur; /* only used here */
extern s32 gVertFarLimitCur;
/* The truck body pool: 16 RacerBody records (0xEC bytes) at gVehObjPool,
   chained through `next` onto the free list (gVehObjFreeListPtr is
   &gVehObjFreeList, used as a list head whose word 0 is `next`). */
extern RacerBody *gVehObjPool;
extern RacerBody *gVehObjFreeListPtr;
extern u32 *gObjAllocObject, *gObjAllocTemplate;
extern u32 gObjAllocFailures;
extern ObjTemplateEntry gObjTemplates[];
extern u32 gObjDoubleListMask;
extern u32 gObjPersistentList[];
extern SceneObject *gObjDormantSentinel;
extern s32 gObjDeactivateFar, gObjDeactivateNear;
extern s32 gObjActivateNear, gObjActivateFar;
extern s32 ObjViewDistSq(SceneObject *, s32);
extern void ObjListBubblePass(SceneObject *, SceneObject *, SceneObject *, s32);
extern void ObjRelinkChildrenSel(s32), ObjRelinkList2000(s32), ObjRelinkList4000(s32);
extern void ObjRelinkPickups(s32), ObjRelinkList1000(s32), ObjRelinkChildren(s32);
extern u32 gObjRelinkSkipMask;
extern s32 gObjFreeLowWater;
extern s32 ListCount(void **node);

/* Reset the object pool: chain all 1600 objects into the free list with
 * flags cleared, empty the active, dormant and per-kind object lists, clear
 * the slot rotation matrix and its companion table, and set up the
 * D_8007F7xx/8xx words. */
void ObjPoolInit(void)
{
    SceneObject **link = gObjFreeListPtr;
    SceneObject *record = gObjPool;
    int i;
    u32 clearFlags;
    SceneObject *active;
    float initialValue;
    i = 1599;
    clearFlags = 0;
    for (; i != 0; i--) {
        *link = record;
        link = &record->next;
        record->flags = clearFlags;
        record++;
    }
    *link = record;
    record->flags = clearFlags;
    record->next = 0;
    gObjSortEnabled = clearFlags;
    gObjActiveList = 0;
    gObjDormantHead = 0;
    gObjPersistentListHead = 0;
    gObjList100[1] = 0;
    gObjList200[1] = 0;
    gPickupList[1] = 0;
    gPropObjList = 0;
    gObjOrphanList[1] = 0;
    gTrackObjList = 0;
    gObjList2000[1] = 0;
    gObjList4000[1] = 0;
    gWheelEulerAngle2 = 0;
    for (i = 15; i != -1; i--) {
        gObjSlotRotMtx[i] = 0;
        gObjListUnusedWords[i] = 0;
    }
    active = gObjActiveSentinel;
    initialValue = gObjFarLimit;
    gVertFarLimitCur = (s32)gVertFarLimit;
    gObjActiveSentinelPtr = active;
    gObjFarLimitCur = initialValue;
}

/* Build the free-record chain used by the adjacent scheduler/object pool. */
void VehObjPoolInit(void) {
    RacerBody *previous = gVehObjFreeListPtr;
    RacerBody *current = gVehObjPool;
    s32 clear = 0;
    s32 remaining = 15;

    do {
        previous->next = (SceneObject *)current;
        previous = current;
        previous->flags = clear;
        current++;
    } while (--remaining != 0);

    previous->next = (SceneObject *)current;
    current->flags = clear;
    current->next = 0;
}

#define OBJECT_REGISTER(type, name, reg) type name

/* Two empty stubs (GameMainStub is called once at boot by GameMain;
 * ObjListUnused1 has no C caller), then ObjAllocClear. */
void GameMainStub(void) {}
void ObjListUnused1(void) {}

/* Allocate and initialize a full model object, retaining reserved fields. */
u32 *ObjAllocClear(u32 *template)
{
    OBJECT_REGISTER(u32 *, object, "$3") = (u32 *)gObjFreeList; /* word view, see ObjAlloc */
    OBJECT_REGISTER(u32 *, result, "$2") = 0;
    OBJECT_REGISTER(u32, value, "$5");
    if (object == 0) {
        OBJECT_REGISTER(u32, failures, "$3") = gObjAllocFailures;
        failures++;
        gObjAllocFailures = failures;
        return 0;
    }
    result = (u32 *)(unsigned long)object[0];
    gObjAllocObject = object;
    gObjAllocTemplate = template;
    gObjFreeList = (SceneObject *)result;
    value = template[0];
    object[0x14 / 4] = value;
    value = template[1];
    result = object;
    result[0x00 / 4] = 0;
    result[0x0C / 4] = 0;
    result[0x04 / 4] = 0;
    result[0x08 / 4] = 0;
    result[0x10 / 4] = 0;
    result[0x18 / 4] = 0;
    result[0x1C / 4] = 0;
    result[0x28 / 4] = 0;
    result[0x2C / 4] = 0;
    result[0x3C / 4] = 0;
    result[0x40 / 4] = 0;
    result[0x44 / 4] = 0;
    result[0x58 / 4] = 0;
    result[0x5C / 4] = 255;
    result[0x30 / 4] = 0;
    result[0x34 / 4] = 0;
    result[0x38 / 4] = 0;
    gObjLastAlloc = (SceneObject *)result;
    result[0x54 / 4] = value;
    return result;
}
#undef OBJECT_REGISTER

/* Allocate a smaller model object from its dedicated free list. Written with
 * word indexes: as SceneObject field stores (in-struct memory) GCC moves the
 * global stores past them, unlike retail. Its last two words (jr ra; nop at
 * 0x80044590) are a separate row, func_80044590, in the function index. */
void *ObjAlloc(u32 *template)
{
    u32 *object = (u32 *)gObjFreeList; /* word view (see above) */
    u32 *result = 0;

    if (object == 0) {
        gObjAllocFailures++;
        return 0;
    }
    result = (u32 *)object[0];
    gObjAllocObject = object;
    gObjAllocTemplate = template;
    gObjFreeList = (SceneObject *)result;
    object[0x14 / 4] = template[0];
    template = (u32 *)template[1];
    result = object;
    object[0x00 / 4] = 0;
    object[0x0C / 4] = 0;
    object[0x04 / 4] = 0;
    object[0x08 / 4] = 0;
    object[0x10 / 4] = 0;
    object[0x58 / 4] = 0;
    object[0x5C / 4] = 255;
    gObjLastAlloc = (SceneObject *)object;
    object[0x54 / 4] = (u32)template;
    return result;
}

/* A truck body (RacerBody) popped from the body pool and filled from the
 * truck's 17-word template (gTruckModels[id].resource): flags, model,
 * paletteTable, dims, frontZ, frontY, wheel[0..1].model, rearZ, rearY,
 * wheel[2..3].model, wheel[0..3].x, partModel. */

/* Pop one runtime object and initialize it from the 17-word model template.
 * As in the retail routine, the caller must supply a nonempty free list. */
RacerBody *VehObjAlloc(u32 *template)
{
    RacerBody *object = (RacerBody *)gVehObjFreeList; /* bodies extend the object head */
    float *auxiliary;
    void *auxiliaryMesh;
    float height;

    gVehObjFreeList = object->next;
    object->flags = *template++;
    object->model = (SceneModel *)*template++;
    object->paletteTable = *template++;
    object->dims = (float *)*template++;
    object->frontZ = *(float *)template++;
    object->frontY = *(float *)template++;
    object->wheel[0].model = (void *)*template++;
    object->wheel[1].model = (void *)*template++;
    object->rearZ = *(float *)template++;
    object->rearY = *(float *)template++;
    object->wheel[2].model = (void *)*template++;
    object->wheel[3].model = (void *)*template++;
    object->wheel[0].x = *(float *)template++;
    object->wheel[1].x = *(float *)template++;
    object->wheel[2].x = *(float *)template++;
    object->wheel[3].x = *(float *)template;
    auxiliaryMesh = (void *)template[1];
    auxiliary = object->dims;

    object->next = 0;
    object->link = 0;
    object->listNext = 0;
    object->slot = 0;
    object->prevSlot = 0;
    object->tag = 0;
    object->kind = 0;
    object->angle[0] = 0;
    object->angle[1] = 0;
    object->angle[2] = 0;
    object->task = 0;
    object->alpha = 255;
    object->steerAngle = 0;
    object->frontSpin = 0;
    object->rearSpin = 0;
    object->chassisAngle[0] = 0;
    object->chassisAngle[1] = 0;
    object->chassisAngle[2] = 0;
    object->wheel[0].sprites = 0;
    object->wheel[1].sprites = 0;
    object->wheel[2].sprites = 0;
    object->wheel[3].sprites = 0;
    object->pos.x = 0;
    object->pos.y = 0;
    object->pos.z = 0;
    object->chassisPos.x = 0;
    object->chassisPos.y = 0;
    object->chassisPos.z = 0;
    object->partModel = auxiliaryMesh;

    height = auxiliary[0];
    object->wheel[0].y = height;
    object->wheel[0].restY = height;
    object->wheel[1].y = height;
    object->wheel[1].restY = height;
    height = auxiliary[1];
    gObjLastAlloc = (SceneObject *)object;
    object->wheel[2].y = height;
    object->wheel[2].restY = height;
    object->wheel[3].y = height;
    object->wheel[3].restY = height;
    return object;
}

/* Reset a model instance without releasing its mesh or free-list linkage. */
void VehObjReset(RacerBody *object)
{
    u32 flags = object->flags;
    float *auxiliary = object->dims;
    float height;

    object->link = 0;
    object->listNext = 0;
    object->slot = 0;
    object->prevSlot = 0;
    object->angle[0] = 0;
    object->angle[1] = 0;
    object->angle[2] = 0;
    object->task = 0;
    object->steerAngle = 0;
    object->frontSpin = 0;
    object->rearSpin = 0;
    object->chassisAngle[0] = 0;
    object->chassisAngle[1] = 0;
    object->chassisAngle[2] = 0;
    object->wheel[0].sprites = 0;
    object->wheel[1].sprites = 0;
    object->wheel[2].sprites = 0;
    object->wheel[3].sprites = 0;
    object->pos.x = 0;
    object->pos.y = 0;
    object->pos.z = 0;
    object->chassisPos.x = 0;
    object->chassisPos.y = 0;
    object->chassisPos.z = 0;
    object->flags = flags & ~0x20000000U;

    height = auxiliary[0];
    object->wheel[0].y = height;
    object->wheel[0].restY = height;
    object->wheel[1].y = height;
    object->wheel[1].restY = height;
    height = auxiliary[1];
    object->wheel[2].y = height;
    object->wheel[2].restY = height;
    object->wheel[3].y = height;
    object->wheel[3].restY = height;
}

/* Allocate an object from template index (gObjTemplates base + offset), set
 * its flags word to 0x10000 and remember it in gObjLastAlloc. ObjAddActive
 * follows in this file. */
SceneObject *ObjAllocIndexed(s32 index)
{
    SceneObject *object = ObjAlloc((u32 *)
        (gObjTemplates[index].offset + gObjTemplates[index].base));
    if (object != 0) object->flags = 0x10000;
    gObjLastAlloc = object;
    return object;
}

void ObjAddActive(volatile u32 *object)
{
    volatile u32 *head;
    u32 flags;
    if (object[5] & gObjFlagHasAnim)
        object[22] = (u32)AnimStart((SceneObject *)object, (s32 *)object[21]); /* raw words: 21 the script, 22 the AnimState */
    flags = object[5] | gObjFlagActive;
    head = (volatile u32 *)&gObjActiveList; /* retail rereads the head word after each store */
    object[5] = flags;
    object[0] = *head;
    object[3] = *head;
    *head = (u32)(unsigned long)object;
}

/* Add an object to the scene: start its animation when it has one (flags &
 * gObjFlagHasAnim; the model word then holds the animation script), then
 * link it into the lists for its flags (ObjLink). */
void ObjAdd(SceneObject *object)
{
    if (object->flags & gObjFlagHasAnim) {
        s32 *script = (s32 *)object->model;
        object->task = (SceneTask *)AnimStart(object, script);
    }
    ObjLink(object);
}

/* File an object into the list selected by its flag bits. */
void ObjLink(SceneObject *object)
{
    u32 flags = object->flags;

    if (flags & 0x400) {
        gPickupCount++;
        ObjListPush((SceneObject *)gPickupList, object); /* list sentinel: listNext at word 1 */
    } else if (flags & 0x800) {
        u32 *list = gObjOrphanList;

        flags = object->slot; /* the parent object (flag 0x800) */
        if ((s32)flags < 0) {
            flags = ((SceneObject *)flags)->flags;
            if ((s32)flags < 0) {
                list = gObjChildLinked;
            }
        }
        ObjListPush((SceneObject *)list, object); /* list sentinel: listNext at word 1 */
    } else if (flags & 0x1000) {
        ObjListPush((SceneObject *)gTrackObjSentinel, object); /* list sentinel: listNext at word 1 */
    } else if (flags & 0x2000) {
        ObjListPush((SceneObject *)gObjList2000, object); /* list sentinel: listNext at word 1 */
    } else if (flags & 0x4000) {
        ObjListPush((SceneObject *)gObjList4000, object); /* list sentinel: listNext at word 1 */
    } else {
        u32 kind;

        flags |= gObjFlagActive;
        kind = flags & gObjFlagPersistent;
        object->flags = flags;
        {
            SceneObject **head = &gObjActiveList;

            object->link = object->next = *head;
            *head = object;
        }
        if (kind) {
            if (flags & gObjDoubleListMask) {
                ObjListPushDouble((ObjDListNode *)gObjPersistentList, (ObjDListNode *)object); /* the object is the list node */
            }
        } else if (flags & 0x100) {
            ObjListPushDouble((ObjDListNode *)gObjList100, (ObjDListNode *)object);
        } else if (flags & 0x200) {
            ObjListPushDouble((ObjDListNode *)gObjList200, (ObjDListNode *)object);
        }
    }
}

/* Add an object to the dormant lists: start its animation when it has one,
 * then push it on the pickup, orphan/child, track, 0x2000 or 0x4000 list by
 * its flags; other objects go on the dormant list and, when persistent (and
 * double-listed) or flagged 0x100/0x200, also on that double list. */
void ObjAddDormant(SceneObject *object)
{
    /* Routing uses the flags captured before the optional callback. */
    u32 flags = object->flags;
    u32 *list;
    if (flags & gObjFlagHasAnim)
        object->task = (SceneTask *)AnimStart(object, (s32 *)object->model); /* the model word holds the script */
    if (flags & 0x400) {
        gPickupCount++;
        ObjListPush(gPickupListPtr, object);
        return;
    } else if (flags & 0x800) {
        flags = object->slot; /* the parent object (flag 0x800) */
        list = gObjOrphanList;
        if ((s32)flags < 0) {
            flags = ((SceneObject *)(unsigned long)flags)->flags;
            if ((s32)flags < 0) list = gObjChildLinked;
        }
    } else if (flags & 0x1000) {
        list = gTrackObjSentinel;
    } else if (flags & 0x2000) {
        list = gObjList2000;
    } else if (flags & 0x4000) {
        list = gObjList4000;
    } else {
        goto ordinary; /* retail block order: the dormant-list code comes last */
    }
    ObjListPush((SceneObject *)list, object); /* list sentinels: listNext at word 1 */
    return;
ordinary:
    {
        u32 mask;
        list = (u32 *)&gObjDormantHead;
        mask = flags & gObjFlagPersistent;
        object->next = (SceneObject *)(unsigned long)list[0];
        list[0] = (u32)(unsigned long)object;
        if (mask) {
            if (!(flags & gObjDoubleListMask)) return;
            list = gObjPersistentList;
        } else if (flags & 0x100) {
            list = gObjList100;
        } else if (flags & 0x200) {
            list = gObjList200;
        } else return;
        ObjListPushDouble((ObjDListNode *)list, (ObjDListNode *)object); /* the object is the list node */
    }
}

/* Push node on the front of a singly linked object list and clear its link
 * word. */
void ObjListPush(SceneObject *head, SceneObject *node) {
    node->listNext = head->listNext;
    head->listNext = node;
    node->link = 0;
}

/* Link node into a doubly linked object list right after head. */
void ObjListPushDouble(ObjDListNode *head, ObjDListNode *node) {
    ObjDListNode *next = head->next;

    node->prev = head;
    node->next = next;
    head->next = node;
    if (next != 0) {
        next->prev = node;
    }
}

/* Turn the packed object IDs of records inside player index's spatial window
   (ahead end minus back end, wrapped by the section count) into object
   pointers: track objects, orphaned children (moved to gObjChildLinked once
   resolved) and pickups. Does nothing if searchCount is 0 or no object is active. */
void ObjResolveLinks(s32 searchCount, s32 index)
{
    /* These globals contain spatial-window endpoint IDs, not timestamps. */
    s32 window_span;
    if (searchCount != 0 && gObjActiveList->next != 0) {
        window_span = (s32)((u32)gWindowAheadEndId[index] - (u32)gWindowBackEndId[index]);
        if (window_span < 0) window_span = (s32)((u32)window_span + (u32)gTrackSectionCount);
        ObjListResolveIds((SceneObject *)&gTrackObjSentinel, searchCount, window_span, index);
        ObjChildrenResolve((SceneObject *)&gObjOrphanList, (SceneObject *)gObjChildLinked, searchCount, window_span);
        ObjListResolveIds((SceneObject *)gPickupList, searchCount, window_span, index);
    }
}

/* slot and prevSlot hold a packed object ID ((index << 16) | 0x8000 once
   shifted, negative for none) until this pass replaces it with the object's
   address; the code stores and tests both forms. */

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

/* Move every child record whose slot and prevSlot both hold packed IDs again
   (bit 31 clear) from gObjChildLinked back to gObjOrphanList. */
void ObjChildrenUnresolve(void)
{
    SceneObject *previous = (SceneObject *)gObjChildLinked;
    SceneObject *destination = (SceneObject *)gObjOrphanList;
    SceneObject *record;
    SceneObject *next, *head;
    u32 first, second;
    while (previous->listNext != 0) {
        record = previous->listNext;
        first = record->slot;
        second = record->prevSlot;
        if ((first & 0x80000000U) || (second & 0x80000000U)) {
            previous = record;
        } else {
            next = record->listNext;
            head = destination->listNext;
            previous->listNext = next;
            record->listNext = head;
            destination->listNext = record;
        }
    }
}

/* Walk the active list and move every object whose view depth for view axis
   (viewDepth[axis]), widened by its model's radius, lies outside
   gObjDeactivateNear..gObjDeactivateFar to the dormant list, clearing
   gObjFlagActive (the previous node gets the link in next and link).
   Labels as in ObjActivateInside: visit is entered both from the restart
   and after each move, with the list test kept in both places. */
void ObjDeactivateOutside(s32 axis)
{
    SceneObject *previous = gObjActiveSentinel;
    SceneObject *destination = gObjDormantSentinel;
    s32 high = gObjDeactivateFar;
    SceneObject *record;
    u32 value;
    s32 radius;
    SceneModel *model;
    u32 temporary;
    s32 *key;
    SceneObject *next;
again:
    value = (u32)previous->next;
    if (!value) return;
visit:
    record = (SceneObject *)value;
    model = record->model;
    key = &record->viewDepth[axis];
    radius = (s32)model->radius;
    value = *key;
    if ((s32)value >= 0) {
        value -= (u32)radius;
        temporary = high < (s32)value;
        if (temporary) goto remove;
        previous = record;
        goto again;
    }
    value += (u32)radius;
    if (gObjDeactivateNear < (s32)value) {
        previous = record;
        goto again;
    }
remove:
    temporary = gObjFlagActive;
    value = record->flags;
    next = destination->next;
    value &= ~temporary;
    record->flags = value;
    value = (u32)record->next;
    previous->link = (SceneObject *)value;
    previous->next = (SceneObject *)value;
    record->next = next;
    destination->next = record;
    if (value) goto visit;
}

/* Walk the list behind gObjDormantHead and move every node whose signed distance
   on axis (ObjViewDistSq), widened by its model's radius,
   falls inside [gObjActivateNear, gObjActivateFar] to the front of gObjActiveList, setting
   gObjFlagActive in its flags and the backup link in link. Returns the
   number of nodes moved. Written with labels like its siblings: the list
   test appears at the restart and after each move (jump2 cross-jumps the two
   copies), and one u32 value carries the link words and the distance. */
s32 ObjActivateInside(s32 axis)
{
    s32 low;
    s32 moved;
    SceneObject *previous;
    SceneObject *destination;
    SceneObject *record;
    SceneObject *head;
    u32 value;
    s32 radius;

    moved = 0;
    previous = (SceneObject *)&gObjDormantHead;
    low = gObjActivateNear;
    destination = (SceneObject *)&gObjActiveList;
again:
    value = (u32)previous->next;
    if (value) goto visit;
    return moved;
visit:
    record = (SceneObject *)value;
    value = ObjViewDistSq(record, axis);
    radius = record->model->radius;
    if ((s32)value < 0) {
        value += radius;
        if ((s32)value >= low) goto insert;
skip:
        previous = record;
        goto again;
    }
    value -= radius;
    if (gObjActivateFar < (s32)value) goto skip;
insert:
    value = record->flags;
    head = destination->next;
    value |= gObjFlagActive;
    record->flags = value;
    value = (u32)record->next;
    moved++;
    record->link = head;
    previous->next = (SceneObject *)value;
    record->next = head;
    destination->next = record;
    if (value) goto visit;
    return moved;
}

/* Bubble-sort the list behind gObjActiveList by descending viewDepth[axis],
   like the twin ObjSortAll (one u32 value carries the next links, hence the
   casts), then refresh every node's backup link. The retail routine
   reads the head node before testing it. All three loops are goto loops. */
void ObjSortActive(s32 axis)
{
    SceneObject *previous;
    SceneObject *current, *next, *head;
    u32 value;
    s32 changed;
    s32 nextKey;

restart:
    previous = (SceneObject *)&gObjActiveList;
    value = (u32)previous->next;
    head = (SceneObject *)value;
    current = (SceneObject *)value;
    value = (u32)((SceneObject *)value)->next;
    changed = 0;
    next = (SceneObject *)value;
    if (head == 0) return;
    if (value) {
again:
        value = current->viewDepth[axis];
        nextKey = next->viewDepth[axis];
        if ((s32)value < nextKey) {
            previous->next = next;
            value = (u32)next->next;
            changed = 1;
            previous = next;
            next->next = current;
            next = (SceneObject *)value;
            current->next = (SceneObject *)value;
            if (value) goto again;
            goto restart;
        }
        previous = current;
        value = (u32)next->next;
        current = next;
        next = (SceneObject *)value;
        if (value) goto again;
        if (changed) goto restart;
    }
    previous = gObjActiveList;
backup:
    value = (u32)previous->next;
    previous->link = (SceneObject *)value;
    previous = (SceneObject *)value;
    if (value) goto backup;
}

/* Bubble-sort the list behind the gObjActiveSentinel sentinel by descending key on
   axis (stopping early if gObjSortEnabled is cleared), refresh every node's backup
   link, then run one bubble pass over the active list and over gObjChildLinked and,
   unless gScreenBlanked is set, the per-axis follow-up passes. The first two
   arguments of ObjListBubblePass are its working registers, so the current
   cursor values are passed through unchanged. */
void ObjSortAll(s32 axis)
{
    SceneObject *previous;
    SceneObject *current, *next, *head;
    u32 value;
    s32 changed;
    s32 nextKey;

    gObjSortEnabled = 1;
restart:
    previous = gObjActiveSentinel;
    value = (u32)previous->next;
    head = (SceneObject *)value;
    current = (SceneObject *)value;
    value = (u32)((SceneObject *)value)->next;
    changed = 0;
    next = (SceneObject *)value;
    if (head == 0) return;
    if (value) {
again:
        value = current->viewDepth[axis];
        nextKey = next->viewDepth[axis];
        if (!gObjSortEnabled) goto sorted;
        if ((s32)value < nextKey) {
            previous->next = next;
            value = (u32)next->next;
            changed = 1;
            previous = next;
            next->next = current;
            next = (SceneObject *)value;
            current->next = (SceneObject *)value;
            if (value) goto again;
            goto restart;
        }
        previous = current;
        value = (u32)next->next;
        current = next;
        next = (SceneObject *)value;
        if (value) goto again;
        if (changed) goto restart;
    }
sorted:
    previous = gObjActiveList;
    do {
        value = (u32)previous->next;
        previous->link = (SceneObject *)value;
        previous = (SceneObject *)value;
    } while (value);
    value = gFrameParity;
    previous = value ? (SceneObject *)gPickupList : (SceneObject *)gObjList2000;
    ObjListBubblePass(next, current, previous, axis);
    ObjListBubblePass(next, current, (SceneObject *)gObjChildLinked, axis);
    value = gScreenBlanked;
    if (!value) {
        ObjRelinkChildrenSel(axis);
        ObjRelinkList2000(axis);
        ObjRelinkList4000(axis);
        ObjRelinkPickups(axis);
        ObjRelinkList1000(axis);
        ObjRelinkChildren(axis);
    }
}

/* One bubble pass over the list after previous (a sentinel; nodes linked by
   listNext, keyed by viewDepth[axis]), like its caller ObjSortAll: a
   movable node (flags & gObjFlagActive) whose key on axis is greater than its
   successor's swaps with it. One u32 value carries each link load and the
   flags word. The first two arguments are the working cursors; callers pass
   their current cursor values, which are overwritten before use. */
void ObjListBubblePass(SceneObject *current, SceneObject *next, SceneObject *previous, s32 axis)
{
    u32 value;
    s32 key, nextKey;

    value = (u32)previous->listNext;
    if (value == 0) return;
    current = (SceneObject *)value;
    next = current->listNext;
    if (next == 0) return;
again:
    key = current->viewDepth[axis];
    nextKey = next->viewDepth[axis];
    value = current->flags;
    if (nextKey < key && (value & gObjFlagActive)) {
        previous->listNext = next;
        value = (u32)next->listNext;
        previous = next;
        next->listNext = current;
        next = (SceneObject *)value;
        current->listNext = (SceneObject *)value;
    } else {
        value = (u32)next->listNext;
        previous = current;
        current = next;
        next = (SceneObject *)value;
    }
    if (value) goto again; /* a do-while loop allocates differently */
}

/* Relink pass over gObjList4000 on axis (ObjListRelink, no skip mask). */
void ObjRelinkList4000(s32 axis)
{
    ObjListRelink(0, (SceneObject *)gObjList4000, axis); /* the sentinel is read as a list head object */
}

/* Relink pass over gObjList2000 on axis (ObjListRelink, no skip mask). */
void ObjRelinkList2000(s32 axis)
{
    ObjListRelink(0, (SceneObject *)gObjList2000, axis); /* the sentinel is read as a list head object */
}

/* Relink pass over the track objects (gTrackObjSentinel) on axis. */
void ObjRelinkList1000(s32 axis)
{
    ObjListRelink(0, (SceneObject *)gTrackObjSentinel, axis); /* the sentinel is read as a list head object */
}

/* Relink pass over the pickup list on axis (ObjListRelink, no skip mask). */
void ObjRelinkPickups(s32 axis)
{
    ObjListRelink(0, (SceneObject *)gPickupList, axis); /* the sentinel is read as a list head object */
}

/* Relink pass over gObjChildLinked on axis, skipping gObjRelinkSkipMask records
   (ObjRelinkChildrenSel handles those). */
void ObjRelinkChildren(s32 axis)
{
    ObjListRelink(gObjRelinkSkipMask, (SceneObject *)gObjChildLinked, axis); /* the sentinel is read as a list head object */
}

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

/* Transform packed XYZ triples by the 3x3 part of a row-stride-four matrix. */
void MtxRotateVecs(RacerVec3 *input, float *matrix, RacerVec3 *output, u32 count)
{
    while (count--) {
        output->x = matrix[0] * input->x + matrix[1] * input->y + matrix[2] * input->z;
        output->y = matrix[4] * input->x + matrix[5] * input->y + matrix[6] * input->z;
        output->z = matrix[8] * input->x + matrix[9] * input->y + matrix[10] * input->z;
        input++;
        output++;
    }
}

/* Count the links in a null-terminated singly linked list. */
s32 ListCount(void **node)
{
    s32 count;

    count = 0;
    while (node != 0) {
        node = (void **)*node;
        count++;
    }
    return count;
}

/* Retain the lowest observed count for the shared linked-list head. */
void ObjTrackFreeLow(void)
{
    s32 count = ListCount((void **)gObjFreeList); /* each object's first word links the list */

    if (count < gObjFreeLowWater) {
        gObjFreeLowWater = count;
    }
}
