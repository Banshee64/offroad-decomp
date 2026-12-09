/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    u8 unk0[0xC];
    s32 used;
    s32 unk10;
} Slot; /* 0x14 bytes */

typedef struct {
    u8 *data;
    u8 unk4[0x2F4 - 0x4];
} Racer; /* 0x2F4 bytes */

typedef struct {
    u8 unk0[0xC];
    s32 frame;
    s32 *frames;
} Anim;

typedef struct {
    u8 unk0[0x14];
    u32 flags;
} Owner;

typedef struct Sprite {
    struct Sprite *next;
    s32 unk4;
    Owner *owner;
    s32 unkC;
    struct Group *group;
    u8 unk14[0x18 - 0x14];
    u32 flags;
    u8 unk1C[0x28 - 0x1C];
    s32 timer0;
    s32 timer1;
    float x;
    float y;
    float z;
    u8 unk3C[0x58 - 0x3C];
    Anim *anim;
} Sprite;

typedef struct Group {
    u8 unk0[0xC];
    Sprite *head;
} Group;

typedef struct {
    u8 unk0[0x1C];
    float x;
    float y;
    float z;
} Base;

typedef struct Particle {
    struct Particle *next;
    Sprite *sprite;
    Base *base;
    float x;
    float y;
    float z;
    float vx;
    float vy;
    float vz;
    s32 age;
} Particle;

extern void TaskSetNext(s32, s32);
extern float RandSignedA(void);
extern void ObjRelease(Sprite *);
extern void ObjFree(Sprite *);
extern s32 gNumPlayers;
extern u32 gObjFlagActive;
extern Particle *gParticleFree;
extern s32 gFrameTicks;
extern s32 gNumParticles;
extern s32 gNumRacers;
extern Racer D_80103C00[];
extern s32 *gCurrentTask;
extern Particle *gParticleList;

/* Clear the per-racer slot flags, then advance every live particle by the
   frame time and free the ones whose sprite animation finished or whose
   timers ran out. Retail shares one register between the slot counter and
   `kill`, and another between `slot` and the sprite's group; the source
   reuses those variables to reproduce that. */
void ParticleUpdateTask(void)
{
    float dt;
    s32 i;
    Particle *prev;
    Particle *p;
    Sprite *s;
    Anim *anim;
    Base *base;
    Slot *slot;
    s32 kill;
    Particle *free;
    Particle *next;

    dt = gFrameTicks;
    for (i = 0; i < gNumRacers; i++) {
        slot = (Slot *)(D_80103C00[i].data + 0x80);
        for (kill = 3; kill >= 0; kill--) {
            slot->used = 0;
            slot++;
        }
    }
    prev = (Particle *)&gParticleList;
    while ((p = prev->next) != 0) {
        s = p->sprite;
        anim = s->anim;
        kill = 0;
        if (gNumPlayers == 1) {
            if (s->timer0 < 0 || !(s->owner->flags & gObjFlagActive)) {
                kill = 1;
            }
        } else if (s->timer0 < 0 && s->timer1 < 0) {
            kill = 2;
            if (p->age == 1) {
                kill = 1;
            } else {
                p->age++;
            }
        }
        if (anim->frame >= *anim->frames - 1 || kill == 1) {
            if (s->flags & 4) {
                ObjFree(s);
            } else {
                ObjRelease(s);
            }
            next = p->next;
            free = gParticleFree;
            gParticleFree = p;
            prev->next = next;
            p->next = free;
            gNumParticles--;
            continue;
        }
        if (kill == 0) {
            s->timer0 = -1;
            s->timer1 = -1;
            p->age = 0;
        }
        if (!(s->flags & 8)) {
            base = p->base;
            if (s->flags & 1) {
                p->x += dt * (RandSignedA() * 4.8f);
                p->z += dt * (RandSignedA() * 4.8f);
            } else if (!(s->flags & 0x20)) {
                p->x += dt * (RandSignedA() * 1.6f);
                p->z += dt * (RandSignedA() * 1.6f);
                if (s->flags & 2) {
                    p->vy -= dt * 0.66f;
                } else {
                    p->vy -= dt * 0.22000001f;
                    p->y += dt * (RandSignedA() * 3.2f);
                }
            }
            p->x += dt * p->vx;
            p->y += dt * p->vy;
            p->z += dt * p->vz;
            s->x = base->x + p->x;
            s->y = base->y + p->y;
            s->z = base->z + p->z;
        } else {
            if (!(s->flags & 0x10)) {
                p->vy -= dt * 0.22000001f;
            }
            s->x += dt * p->vx;
            s->y += dt * p->vy;
            s->z += dt * p->vz;
        }
        prev = p;
        if (!(s->flags & 4)) {
            slot = (Slot *)s->group; /* reused as the group pointer */
            s->next = ((struct Group *)slot)->head;
            ((struct Group *)slot)->head = s;
        }
    }
    TaskSetNext(gCurrentTask[1], 1);
}
