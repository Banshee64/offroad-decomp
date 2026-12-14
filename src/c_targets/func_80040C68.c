/* kmc-flags: -g */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_object.h"

extern SceneObject *gObjActiveSentinel;
extern s32 D_8007F9B8; /* initialised data 0x0000FFFF and never written in the C, so the != 0x8000 test always passes */
extern u32 TrackSectionAt(float, float, s32);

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
        if (D_8007F9B8 != 0x8000 && (node->tag & 1)) {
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
