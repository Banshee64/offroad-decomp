/* kmc-flags: -g */
/* Allocate a kind-6 object that copies the parent's position and angles,
   takes its tag without bits 16-23 and keeps the parent in its slot word. */
#include "offroad_dma_matching.h"
#include "offroad_scene.h"

extern SceneObject *ObjAllocIndexed(u32);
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
