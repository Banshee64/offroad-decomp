/* Object release and freeing by tag (0x8004C190-0x8004CDD0).
 * One retail object: a pad word follows it. */
/* module: 0x8004C190 0x8004CDD0 */
/* kmc-flags: -g */
#include "offroad_racer.h"
#include "offroad_draw.h"
#include "offroad_object_lifecycle.h"
#include "offroad_scheduler_matching.h"
#include "offroad_scene.h"
#include "offroad_object.h"
#include "offroad_types.h"
#include "offroad_names.h"
#include "offroad_camera.h"

extern RacerVec3 *gSubXformVertsPtr;
extern void ObjFreeTagged800(u32, u32), ObjFreeTagged1000(u32, u32);
extern void ObjFreeTaggedDormant(u32, u32), ObjFreeTaggedActive(u32, u32);
extern SceneObject *gObjActiveSentinel;
extern SceneObject *gObjDormantSentinel;
extern float gOneOver32;

/* Expand the model's six bounds to eight corners, transform them, and select lowest Y. */
RacerVec3 *BoxLowestCorner(SceneModel *model, MtxF34 *matrix)
{
    float *corners = &gXformVertsPtr->x;
    float minimum = gReciprocals[0];
    RacerVec3 *lowest;
    RacerVec3 *out;
    RacerVec3 *point;
    s32 i;
    corners[0] = model->min.x;
    corners[1] = model->min.y;
    corners[2] = model->min.z;
    corners[3] = model->max.x;
    corners[4] = model->min.y;
    corners[5] = model->min.z;
    corners[6] = model->max.x;
    corners[7] = model->min.y;
    corners[8] = model->max.z;
    corners[9] = model->min.x;
    corners[10] = model->min.y;
    corners[11] = model->max.z;
    corners[12] = model->min.x;
    corners[13] = model->max.y;
    corners[14] = model->min.z;
    corners[15] = model->max.x;
    corners[16] = model->max.y;
    corners[17] = model->min.z;
    corners[18] = model->max.x;
    corners[19] = model->max.y;
    corners[20] = model->max.z;
    corners[21] = model->min.x;
    corners[22] = model->max.y;
    corners[23] = model->max.z;
    point = (RacerVec3 *)corners;
    lowest = gSubXformVertsPtr;
    out = lowest;
    for (i = 0; i < 8; i++) {
        out[i].x = (point[i].x * matrix->m[0][0] + point[i].y * matrix->m[0][1]) + point[i].z * matrix->m[0][2];
        out[i].y = (point[i].x * matrix->m[1][0] + point[i].y * matrix->m[1][1]) + point[i].z * matrix->m[1][2];
        out[i].z = (point[i].x * matrix->m[2][0] + point[i].y * matrix->m[2][1]) + point[i].z * matrix->m[2][2];
        if (out[i].y < minimum) {
            minimum = out[i].y;
            lowest = &out[i];
        }
    }
    return lowest;
}

/* Largest absolute X coordinate in a packed XYZ array; empty input returns zero. */
float VecArrayMaxAbsX(RacerVec3 *points, s32 count)
{
    float maximum = 0.0f;
    s32 i;
    for (i = 0; i < count; i++) {
        float value = points->x;
        if (value < 0.0f) value = -value;
        points++;
        if (maximum < value) maximum = value;
    }
    return maximum;
}

/* Largest absolute Y coordinate in a packed XYZ array; empty input returns zero. */
float VecArrayMaxAbsY(RacerVec3 *points, s32 count)
{
    float maximum = 0.0f;
    s32 i;
    for (i = 0; i < count; i++) {
        float value = points->y;
        if (value < 0.0f) value = -value;
        points++;
        if (maximum < value) maximum = value;
    }
    return maximum;
}

/* Largest absolute Z coordinate in a packed XYZ array; empty input returns zero. */
float VecArrayMaxAbsZ(RacerVec3 *points, s32 count)
{
    float maximum = 0.0f;
    s32 i;
    for (i = 0; i < count; i++) {
        float value = points->z;
        if (value < 0.0f) value = -value;
        points++;
        if (maximum < value) maximum = value;
    }
    return maximum;
}

/* Move `object` from the gObjUnlinkedListPtr secondary list to the head of the
   gObjLinkedListPtr list and return that list's previous head. The miss path
   falls off the end, as retail does (beqz straight to jr ra, v0 unset).
   The return value is the evidence: local-alloc gives the old head v0 only
   through the return-register suggestion; as a void function the two tail
   loads tie and node->listNext takes v0 instead. Callers ignore it. */
SceneObject *ObjListMoveToLinked(SceneObject *object) {
    SceneObject *node, *destination, *previous, *oldNext, *oldDest;

    node = gObjUnlinkedListPtr;
    destination = gObjLinkedListPtr;
loop:
    previous = node;
    node = node->listNext;
    if (node) {
        if (object != node) goto loop; /* a C loop adds a loop exit block */
        oldNext = node->listNext;
        oldDest = destination->listNext;
        previous->listNext = oldNext;
        node->listNext = oldDest;
        destination->listNext = node;
        return oldDest;
    }
}

/* Stop an object's anim and task and push it on the free list. */
void ObjRelease(SceneObject *object) {
    if (object->flags & gObjFlagHasAnim) AnimStop(object);
    if (object->flags & gObjFlagHasTask) ObjKillTask(object);
    object->next = gObjFreeList;
    gObjFreeList = object;
}

/* Find object on the secondary list after node, unlink and free it: vehicle
   objects (flag 0x2000) go to gVehObjFreeList; others stop their anim and task,
   go to gObjFreeList and lose gObjFlagActive (pickups, flag 0x400, also lower
   gPickupCount). Flag 0x1000 objects lower their section's object count. */
void ObjFreeFromList(SceneObject *object, SceneObject *node) {
    SceneObject *previous;
    do {
        previous = node;
        node = node->listNext;
        if (!node) return;
    } while (node != object);
    if (object->flags & 0x1000) gSectionObjCounts[OBJ_SECTION(object)]--;
    if (object->flags & 0x2000) {
        previous->listNext = object->listNext;
        object->next = gVehObjFreeList;
        gVehObjFreeList = object;
    } else {
        if (object->flags & 0x400) gPickupCount--;
        if (object->flags & gObjFlagHasAnim) AnimStop(object);
        if (object->flags & gObjFlagHasTask) ObjKillTask(object);
        previous->listNext = object->listNext;
        object->next = gObjFreeList;
        gObjFreeList = object;
        object->flags &= ~gObjFlagActive;
    }
}

/* Free an object from whichever list holds it: the active or dormant list
   (stopping its anim and task and leaving its double list), or through
   ObjFreeFromList for the 0x800 linked/unlinked lists, pickups (0x400), the
   0x1000 list or the 0x4000 list. */
void ObjFree(SceneObject *object) {
    SceneObject *node, *previous, *selected;
    if (object->flags & gObjFlagActive) {
        node = gObjActiveSentinel;
    }
    else node = gObjDormantSentinel;
    if (!(object->flags & 0x5400)) {
        if (!(object->flags & 0x800)) {
            do {
                previous = node;
                node = node->next;
                if (!node) return;
            } while (node != object);
            if (object->flags & gObjFlagHasAnim) AnimStop(object);
            if (object->flags & gObjFlagHasTask) ObjKillTask(object);
            if (object->flags & 0x300) ObjDListUnlink((ObjDListNode *)object); /* the object is the list node */
            previous->next = object->next;
            object->next = gObjFreeList;
            gObjFreeList = object;
        } else {
            ObjFreeFromList(object, gObjLinkedListPtr);
            selected = gObjUnlinkedListPtr;
            ObjFreeFromList(object, selected);
        }
    } else if (object->flags & 0x400) {
        selected = gPickupListPtr;
        ObjFreeFromList(object, selected);
    } else if (object->flags & 0x1000) {
        selected = gObjList1000Ptr;
        ObjFreeFromList(object, selected);
    }
    else ObjFreeFromList(object, gObjList4000Ptr);
}

/* ObjFreeFromList on the 0x2000 object list. */
void ObjFreeFromList2000(SceneObject *object) {
    ObjFreeFromList(object, gObjList2000Ptr);
}

/* Free every object whose tag & mask == id, from all four tagged lists. */
void ObjFreeTagged(u32 id, u32 mask)
{
    ObjFreeTagged800(id, mask);
    ObjFreeTagged1000(id, mask);
    ObjFreeTaggedDormant(id, mask);
    ObjFreeTaggedActive(id, mask);
}

/* Free every active object whose tag & mask == id, unless it is gObjFlagPersistent. */
void ObjFreeTaggedActive(u32 id, u32 mask)
{
    SceneObject *current = gObjActiveSentinel;
    SceneObject *previous;
    SceneObject *retired;

    for (;;) {
        previous = current;
        current = current->next;
        if (!current) {
            return;
        }
        for (;;) {
            u32 flags;
            SceneObject *old_free;

            retired = current;
            if ((current->tag & mask) != id) {
                break;
            }
            flags = current->flags;
            if (flags & gObjFlagPersistent) {
                break;
            }
            if (flags & gObjFlagHasAnim) AnimStop(current);
            if (current->flags & gObjFlagHasTask) ObjKillTask(current);
            if (current->flags & 0x300) ObjDListUnlink((ObjDListNode *)current); /* the object is the list node */
            current->flags &= ~gObjFlagActive;
            current = current->next;
            old_free = gObjFreeList;
            gObjFreeList = retired;
            previous->link = current;
            previous->next = current;
            retired->next = old_free;
            if (!current) {
                return;
            }
        }
    }
}

/* Free the objects on the secondary list after current whose tag & mask == id;
 * gObjFlagPersistent ones only go inactive, with slot and prevSlot pointers turned back into ids. */
void ObjSubListFreeTagged(SceneObject *current, u32 id, u32 mask)
{
    SceneObject *previous;
    SceneObject *retired;
    u32 flags;
    SceneObject *link;

    for (;;) {
        previous = current;
        current = current->listNext;
check:
        if (!current) {
            return;
        }
        retired = current;
        if ((retired->tag & mask) != id) {
            continue;
        }
        flags = retired->flags;
        if (flags & gObjFlagPersistent) {
            retired->flags = flags & ~gObjFlagActive;
            if (retired->slot & 0x80000000) {
                retired->slot = ((SceneObject *)(unsigned long)retired->slot)->tag >> 16;
            }
            if (retired->prevSlot & 0x80000000) {
                retired->prevSlot = ((SceneObject *)(unsigned long)retired->prevSlot)->tag >> 16;
            }
            continue;
        }
        if (flags & 0x1000) {
            gSectionObjCounts[((s32)retired->tag >> 16) & 0xFF]--;
        }
        if (retired->flags & gObjFlagHasAnim) {
            AnimStop(retired);
        }
        if (retired->flags & gObjFlagHasTask) {
            ObjKillTask(retired);
        }
        current->flags &= ~gObjFlagActive;
        current = current->listNext;
        link = gObjFreeList;
        gObjFreeList = retired;
        previous->listNext = current;
        retired->next = link;
        goto check; /* re-test without stepping; a nested loop changes 10 words */
    }
}

/* Free the tagged objects (tag & mask == id) on the 0x1000 list. */
void ObjFreeTagged1000(u32 id, u32 mask)
{
    ObjSubListFreeTagged(gObjList1000Ptr, id, mask);
}

/* Free the tagged objects (tag & mask == id) on the pickup (0x400) list. */
void ObjFreeTagged400(u32 id, u32 mask)
{
    ObjSubListFreeTagged(gPickupListPtr, id, mask);
}

/* Free the tagged objects (tag & mask == id) on the linked and unlinked 0x800 lists. */
void ObjFreeTagged800(u32 id, u32 mask)
{
    ObjSubListFreeTagged(gObjLinkedListPtr, id, mask);
    ObjSubListFreeTagged(gObjUnlinkedListPtr, id, mask);
}

/* Free every dormant object whose tag & mask == id, unless it is gObjFlagPersistent. */
void ObjFreeTaggedDormant(u32 id, u32 mask)
{
    SceneObject *current = gObjDormantSentinel;
    SceneObject *previous;
    SceneObject *retired;

    for (;;) {
        previous = current;
        current = current->next;
        for (;;) {
            u32 flags;
            SceneObject *old_free;

            if (!current) {
                return;
            }
            retired = current;
            if ((retired->tag & mask) != id) {
                break;
            }
            flags = retired->flags;
            if (flags & gObjFlagPersistent) {
                break;
            }
            if (flags & gObjFlagHasAnim) AnimStop(retired);
            if (retired->flags & gObjFlagHasTask) ObjKillTask(retired);
            if (retired->flags & 0x300) ObjDListUnlink((ObjDListNode *)retired); /* the object is the list node */
            current = current->next;
            old_free = gObjFreeList;
            gObjFreeList = retired;
            previous->next = current;
            retired->next = old_free;
        }
    }
}

/* Unlink a node from its doubly linked object list. */
void ObjDListUnlink(ObjDListNode *node) {
    node->prev->next = node->next;
    if (node->next != 0) node->next->prev = node->prev;
}

/* Squared view-space distance of an object's position, signed by the side
 * of the view plane, stored in object->viewDepth[slot] and returned (caller
 * ObjActivateInside uses the result). Matching notes:
 * - The y row and the sign share one variable: `y` is live across the
 *   branch, so it is not local, and local-alloc cannot tie the partial sum
 *   to it; (P + Q) + R then lands in R's register as in retail.
 * - y's row is summed in two statements (`y = P + Q + R; y += cam->mtx[0][3];`), as is
 *   x's; z's is one expression.
 * - px is reused for the unscaled x row (`px = x;`), giving retail's mov.s;
 *   the sign test reads it.
 * - One sum expression; `sum *= y;` before the truncation.
 * - Returning the stored int gives the mfc1 v0 / sw tail. */

s32 ObjViewDistSq(SceneObject *object, s32 slot)
{
    Camera *cam;
    float px;
    float py;
    float pz;
    float x;
    float y;
    float z;
    float sum;

    py = object->pos.y;
    pz = object->pos.z;
    cam = gCamera;
    px = object->pos.x;
    y = px * cam->mtx[0][0] + py * cam->mtx[0][1] + pz * cam->mtx[0][2];
    y += cam->mtx[0][3];
    x = px * cam->mtx[2][0] + py * cam->mtx[2][1] + pz * cam->mtx[2][2];
    x += cam->mtx[2][3];
    z = px * cam->mtx[1][0] + py * cam->mtx[1][1] + pz * cam->mtx[1][2] + cam->mtx[1][3];
    px = x;
    x *= gOneOver32;
    y *= gOneOver32;
    z *= gOneOver32;
    sum = x * x + y * y + z * z;

    y = 1.0f;
    if (px < 0.0f) {
        y = -1.0f;
    }
    sum *= y;
    return object->viewDepth[slot] = (s32)sum;
}
