/* kmc-flags: -g */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_types.h"

typedef struct {
    float radius;
} Model;

typedef struct SceneObj SceneObj;
struct SceneObj {
    SceneObj *next;
    u8 pad4[0x10];
    u32 flags;
    union {
        u32 word;
        struct {
            u8 unk18;
            u8 section;
            u16 unk1A;
        } b;
    } tag;
    u8 pad1C[0xC];
    s32 unk28[2];
    float pos[3];
    u8 pad3C[0x18];
    Model *model;
};

extern SceneObj *gObjActiveSentinel;
extern s32 D_8007F9B8;
extern u32 TrackSectionAt(float, float, s32);

/* Refresh *key for (x, z), then pick the listed node within its radius and
   key distance < 2 whose unk28[slot] is smallest. */
s32 ObjFindNearestAt(float x, float z, s32 *key, SceneObj **out, s32 unused, s32 slot)
{
    SceneObj *node;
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
        float r;

        if (!(node->flags & 0x300)) {
            continue;
        }
        if (D_8007F9B8 != 0x8000 && (node->tag.word & 1)) {
            continue;
        }
        diff = *key - node->tag.b.section;
        if (diff < 0) {
            diff = node->tag.b.section - *key;
        }
        if (diff >= 2) {
            continue;
        }
        dx = x - node->pos[0];
        dx *= dx;
        dz = z - node->pos[2];
        dz *= dz;
        r = node->model->radius;
        r *= r;
        if (dz + dx <= r && node->unk28[slot] < best) {
            best = node->unk28[slot];
            *out = node;
            found = 1;
        }
    }
    return found;
}
