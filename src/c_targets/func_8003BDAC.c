/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct ObjectLink {
    struct ObjectLink *next;
    u32 *object;
} ObjectLink;

extern ObjectLink *gParticleFree, *gParticleList;
extern s32 gNumParticles;
extern u16 gObjSerial;
extern u32 AnimStart(u32 *, u32);

/* Take a link from the free list, push it on the active list for object,
   stamp the object with the next serial and inherit fields from owner. */
ObjectLink *ParticleAlloc(u32 *object, u32 *owner, u32 flags)
{
    ObjectLink *link = gParticleFree;
    ObjectLink *head = gParticleList;
    ObjectLink *next = link->next;

    gNumParticles++;
    link->next = head;
    link->object = object;
    gParticleList = link;
    object[6] = (gObjSerial++ << 16) | 0x1000 | flags;
    object[15] = 0;
    object[17] = 0;
    gParticleFree = next;
    object[22] = AnimStart(object, object[21]);
    object[2] = (u32)(unsigned long)owner;
    object[10] = owner[10];
    object[11] = owner[11];
    return link;
}
