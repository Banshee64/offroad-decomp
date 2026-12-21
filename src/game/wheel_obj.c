/* Racer wheel objects and nearest-object search (0x800408D0-0x80040DC0).
 * One retail object: a pad word follows it. */
/* module: 0x800408D0 0x80040DC0 */
/* kmc-flags: -g */
#include "offroad_dma_matching.h"
#include "offroad_scene.h"
#include "offroad_object.h"
#include "offroad_racer.h"
#include "offroad_track.h"
#include "offroad_collision.h"

typedef struct {
    s32 surface; /* RacerWheel.surface */
    u32 surfaceFlags;
    u32 terrainFlags;
    struct SceneObject *groundObj; /* RacerWheel.groundObj */
    void *groundTri; /* RacerWheel.groundTri */
    s32 cell;
    s32 groundKey; /* RacerWheel.groundKey */
    u8 pad1C[0x68 - 0x1C];
} WheelGroundView;

extern SceneObject *gObjActiveSentinel;
extern s32 gWheelNodeSkipTag; /* initialised data 0x0000FFFF and never written in the C, so the != 0x8000 test always passes */

/* Allocate a kind-6 object that copies the parent's position and angles,
   takes its tag without bits 16-23 and keeps the parent in its slot word. */

SceneObject *ObjCloneAttached(SceneObject *parent)
{
    SceneObject *child = ObjAllocIndexed(0);
    u32 tag;
    child->pos.x = parent->pos.x;
    child->pos.y = parent->pos.y;
    child->pos.z = parent->pos.z;
    child->angle[0] = parent->angle[0];
    child->angle[1] = parent->angle[1];
    child->angle[2] = parent->angle[2];
    tag = parent->tag & 0xFF00FFFFu;
    child->kind = 6;
    child->slot = (s32)parent; /* kind 6: the slot word holds the parent object */
    child->tag = tag;
    return child;
}

/* Point the four wheels' ground at the racer's wheel object and set the
   attached flag. Retail walks the wheels from their surface word (Racer
   0x160 = wheel[0].surface, base register racer + 0x160, then offsets 0,
   0xC, 0x10, 0x18), so the loop uses a view of each RacerWheel that starts
   there; &racer->wheel[i] gives offsets from 0x118 instead. */
void RacerAttachWheelObj(Racer *racer, u32 surface)
{
    s32 i;
    WheelGroundView *slot = (WheelGroundView *)&racer->wheel[0].surface;
    for (i = 0; i < 4; i++) {
        struct SceneObject *companion = racer->wheelObj;
        slot[i].groundTri = 0;
        slot[i].groundKey = -1;
        slot[i].surface = surface;
        slot[i].groundObj = companion;
    }
    racer->flags |= 0x02000000u;
}

/* Wheel-object upkeep: while a wheel standing on the racer's wheel object
 * has flags bit 31 set, copy the parent's position and angles to it;
 * otherwise clear the attached flag, release it and clear the wheels'
 * references to it. */

void RacerUpdateWheelObj(Racer *racer)
{
    SceneObject *companion = racer->wheelObj;
    SceneObject *parent = (SceneObject *)companion->slot;
    s32 i;
    for (i = 0; i < 4; i++) {
        if (racer->wheel[i].groundObj == companion && (racer->wheel[i].flags & 0x80000000)) {
            companion->pos.x = parent->pos.x;
            companion->pos.y = parent->pos.y;
            companion->pos.z = parent->pos.z;
            companion->angle[0] = parent->angle[0];
            companion->angle[1] = parent->angle[1];
            companion->angle[2] = parent->angle[2];
            return;
        }
    }
    racer->flags &= 0xFDFFFFFF;
    ObjRelease(companion);
    racer->wheelObj = 0;
    for (i = 0; i < 4; i++) {
        if (racer->wheel[i].groundObj == companion) {
            racer->wheel[i].groundObj = 0;
            racer->wheel[i].groundKey = -1;
        }
    }
}

/* Detach the racer's wheel object: clear the attached flag, release it, and
   reset any wheel still standing on it. */
void RacerDetachWheelObj(Racer *racer)
{
    struct SceneObject *detached = racer->wheelObj;
    s32 i;

    racer->flags &= ~0x02000000u;
    ObjRelease(detached);
    racer->wheelObj = 0;
    for (i = 0; i < 4; i++) {
        if (racer->wheel[i].groundObj == detached) {
            racer->wheel[i].groundObj = 0;
            racer->wheel[i].groundKey = -1;
        }
    }
}

/* Walks a collision cell's item list (after the six count words) and returns
   the first surface height CollShapeHeightAny finds for a flagged item whose
   radius covers (x, z). The induction pointer is &item->z because z is the
   last field read. A second item pointer `cursor` holds the list base and
   then the current item for the radius read; that extra use orders the count loads as in retail. */

/* Test (x, z) against the flag-0x200 items of track section *index (items
   after six count words); return the first CollShapeHeightAny hit, or
   1.17549421e-38f (FLT_MIN) for no hit. */
float CollSectionItemsHeight(float x, float z, s32 *index, float *normalOut, s32 *unusedFace)
{
    TrackSectionData *entry = gTrackSections[*index].data;
    s32 *counts = entry->groupCount;
    s32 skip = counts[0] + counts[1] + counts[2] + counts[3] + counts[4] + counts[5];
    s32 n = counts[6] - skip;
    TrackItem *item;
    TrackItem *cursor;
    float radiusSq;

    /* the items follow the six group counts and itemCount */
    cursor = entry->items;
    item = cursor + skip;
    while (n-- > 0) {
        if (item->flags & 0x200) {
            float dx;
            float dz;

            dx = x - item->pos.x;
            dx *= dx;
            cursor = item;
            radiusSq = cursor->model->radius;
            radiusSq *= radiusSq;
            dz = z - item->pos.z;
            dz *= dz;
            if (dz + dx <= radiusSq) {
                float result = CollShapeHeightAny(x, z, item, normalOut);

                if (result != 1.17549421e-38f) {
                    return result;
                }
            }
        }
        item++;
    }
    return 1.17549421e-38f;
}

/* Refresh *key for (x, z), then pick the listed node within its radius and
   key distance < 2 whose viewDepth[slot] is smallest. */
s32 ObjFindNearestAt(float x, float z, s32 *key, SceneObject **out, s32 unused, s32 slot)
{
    SceneObject *node;
    s32 best;
    s32 found = 0;

    *key = TrackSectionAt(x, z, *key);
    *out = 0;
    best = 0x7FFFFFFF;
    node = gObjActiveSentinel; /* list sentinel; its next is the first node */
    for (node = node->next; node != 0; node = node->next) {
        s32 diff;
        float dx;
        float dz;
        float radiusSq;

        if (!(node->flags & 0x300)) {
            continue;
        }
        if (gWheelNodeSkipTag != 0x8000 && (node->tag & 1)) {
            continue;
        }
        diff = *key - OBJ_SECTION(node);
        if (diff < 0) {
            diff = OBJ_SECTION(node) - *key;
        }
        if (diff >= 2) {
            continue;
        }
        dx = x - node->pos.x;
        dx *= dx;
        dz = z - node->pos.z;
        dz *= dz;
        radiusSq = node->model->radius;
        radiusSq *= radiusSq;
        if (dz + dx <= radiusSq && node->viewDepth[slot] < best) {
            best = node->viewDepth[slot];
            *out = node;
            found = 1;
        }
    }
    return found;
}
