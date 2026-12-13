/* kmc-flags: -g */
#include "offroad_object.h"

extern Particle *gParticleFree, *gParticleList;
extern s32 gNumParticles;
extern u16 gObjSerial;
extern AnimState *AnimStart(ParticleSprite *, u32 *);

/* Take a link from the free list, push it on the active list for object,
   stamp the object with the next serial and inherit fields from owner. */
Particle *ParticleAlloc(ParticleSprite *object, SceneObject *owner, u32 flags)
{
    Particle *link = gParticleFree;
    Particle *head = gParticleList;
    Particle *next = link->next;

    gNumParticles++;
    link->next = head;
    link->sprite = object;
    gParticleList = link;
    object->tag = (gObjSerial++ << 16) | 0x1000 | flags;
    object->angle[0] = 0;
    object->angle[2] = 0;
    gParticleFree = next;
    object->anim = AnimStart(object, object->model);
    object->owner = owner;
    object->viewDepth[0] = owner->viewDepth[0];
    object->viewDepth[1] = owner->viewDepth[1];
    return link;
}
