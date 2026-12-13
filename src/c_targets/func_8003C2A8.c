/* kmc-flags: -g */
#include "offroad_object.h"

extern void TaskSetNext(s32, s32);
extern float RandSignedA(void);
extern void ObjRelease(ParticleSprite *);
extern void ObjFree(ParticleSprite *);
extern s32 gNumPlayers;
extern u32 gObjFlagActive;
extern Particle *gParticleFree;
extern s32 gFrameTicks;
extern s32 gNumParticles;
extern s32 gNumRacers;
extern Racer gRacers[];
extern GameTask *gCurrentTask;
extern Particle *gParticleList;

/* Empty the trucks' wheel sprite lists, then advance every live particle by the
   frame time and free the ones whose sprite animation finished or whose
   timers ran out. Retail shares one register between the slot counter and
   `kill`, and another between `slot` and the sprite's wheel; the source
   reuses those variables to reproduce that. */
void ParticleUpdateTask(void)
{
    float dt;
    s32 i;
    Particle *prev;
    Particle *p;
    ParticleSprite *s;
    AnimState *anim;
    RacerWheel *base;
    BodyWheel *slot;
    s32 kill;
    Particle *free;
    Particle *next;

    dt = gFrameTicks;
    for (i = 0; i < gNumRacers; i++) {
        slot = gRacers[i].body->wheel;
        for (kill = 3; kill >= 0; kill--) {
            slot->sprites = 0;
            slot++;
        }
    }
    prev = (Particle *)&gParticleList;
    while ((p = prev->next) != 0) {
        s = p->sprite;
        anim = s->anim;
        kill = 0;
        if (gNumPlayers == 1) {
            if (s->viewDepth[0] < 0 || !(s->owner->flags & gObjFlagActive)) {
                kill = 1;
            }
        } else if (s->viewDepth[0] < 0 && s->viewDepth[1] < 0) {
            kill = 2;
            if (p->age == 1) {
                kill = 1;
            } else {
                p->age++;
            }
        }
        if (anim->pc >= *anim->script - 1 || kill == 1) {
            if (s->tag & 4) {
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
            s->viewDepth[0] = -1;
            s->viewDepth[1] = -1;
            p->age = 0;
        }
        if (!(s->tag & 8)) {
            base = p->wheel;
            if (s->tag & 1) {
                p->x += dt * (RandSignedA() * 4.8f);
                p->z += dt * (RandSignedA() * 4.8f);
            } else if (!(s->tag & 0x20)) {
                p->x += dt * (RandSignedA() * 1.6f);
                p->z += dt * (RandSignedA() * 1.6f);
                if (s->tag & 2) {
                    p->vy -= dt * 0.66f;
                } else {
                    p->vy -= dt * 0.22000001f;
                    p->y += dt * (RandSignedA() * 3.2f);
                }
            }
            p->x += dt * p->vx;
            p->y += dt * p->vy;
            p->z += dt * p->vz;
            s->pos.x = base->worldPos.x + p->x;
            s->pos.y = base->worldPos.y + p->y;
            s->pos.z = base->worldPos.z + p->z;
        } else {
            if (!(s->tag & 0x10)) {
                p->vy -= dt * 0.22000001f;
            }
            s->pos.x += dt * p->vx;
            s->pos.y += dt * p->vy;
            s->pos.z += dt * p->vz;
        }
        prev = p;
        if (!(s->tag & 4)) {
            slot = s->wheel; /* BodyWheel.sprites: the wheel's pending sprite list */
            s->next = (ParticleSprite *)slot->sprites;
            slot->sprites = (SceneObject *)s;
        }
    }
    TaskSetNext(gCurrentTask->callback, 1);
}
