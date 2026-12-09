/* kmc-flags: -g */
/* Construct a companion and copy its initial position and orientation words. */
#include "offroad_dma_matching.h"

typedef struct SceneObj SceneObj;
struct SceneObj {
    u8 pad0[0x8];
    SceneObj *parent;
    u8 padC[0xC];
    u32 tag;
    u32 kind;
    u8 pad20[0x10];
    float pos[3];
    u32 angle[3];
};

extern SceneObj *ObjAllocIndexed(u32);
SceneObj *ObjCloneAttached(SceneObj *parent)
{
    SceneObj *child = ObjAllocIndexed(0);
    u32 tag;
    child->pos[0] = parent->pos[0];
    child->pos[1] = parent->pos[1];
    child->pos[2] = parent->pos[2];
    child->angle[0] = parent->angle[0];
    child->angle[1] = parent->angle[1];
    child->angle[2] = parent->angle[2];
    tag = parent->tag & 0xFF00FFFFu;
    child->kind = 6;
    child->parent = parent;
    child->tag = tag;
    return child;
}
