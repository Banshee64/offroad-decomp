/* kmc-flags: -g */
#include "offroad_object.h"

extern Particle *gParticleFree, *gParticleList;
extern u16 gObjSerial;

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
    object->anim = AnimStart((SceneObject *)object, (s32 *)object->model); /* the sprite has the object head; model is its script */
    object->owner = owner;
    object->viewDepth[0] = owner->viewDepth[0];
    object->viewDepth[1] = owner->viewDepth[1];
    return link;
}
