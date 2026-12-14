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
    Particle *particle;
    ParticleSprite *sprite;
    AnimState *anim;
    RacerWheel *base;
    BodyWheel *slot;
    s32 kill;
    Particle *freeHead;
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
    while ((particle = prev->next) != 0) {
        sprite = particle->sprite;
        anim = sprite->anim;
        kill = 0;
        if (gNumPlayers == 1) {
            if (sprite->viewDepth[0] < 0 || !(sprite->owner->flags & gObjFlagActive)) {
                kill = 1;
            }
        } else if (sprite->viewDepth[0] < 0 && sprite->viewDepth[1] < 0) {
            kill = 2;
            if (particle->age == 1) {
                kill = 1;
            } else {
                particle->age++;
            }
        }
        if (anim->pc >= *anim->script - 1 || kill == 1) {
            if (sprite->tag & 4) {
                ObjFree(sprite);
            } else {
                ObjRelease(sprite);
            }
            next = particle->next;
            freeHead = gParticleFree;
            gParticleFree = particle;
            prev->next = next;
            particle->next = freeHead;
            gNumParticles--;
            continue;
        }
        if (kill == 0) {
            sprite->viewDepth[0] = -1;
            sprite->viewDepth[1] = -1;
            particle->age = 0;
        }
        if (!(sprite->tag & 8)) {
            base = particle->wheel;
            if (sprite->tag & 1) {
                particle->x += dt * (RandSignedA() * 4.8f);
                particle->z += dt * (RandSignedA() * 4.8f);
            } else if (!(sprite->tag & 0x20)) {
                particle->x += dt * (RandSignedA() * 1.6f);
                particle->z += dt * (RandSignedA() * 1.6f);
                if (sprite->tag & 2) {
                    particle->vy -= dt * 0.66f;
                } else {
                    particle->vy -= dt * 0.22000001f;
                    particle->y += dt * (RandSignedA() * 3.2f);
                }
            }
            particle->x += dt * particle->vx;
            particle->y += dt * particle->vy;
            particle->z += dt * particle->vz;
            sprite->pos.x = base->worldPos.x + particle->x;
            sprite->pos.y = base->worldPos.y + particle->y;
            sprite->pos.z = base->worldPos.z + particle->z;
        } else {
            if (!(sprite->tag & 0x10)) {
                particle->vy -= dt * 0.22000001f;
            }
            sprite->pos.x += dt * particle->vx;
            sprite->pos.y += dt * particle->vy;
            sprite->pos.z += dt * particle->vz;
        }
        prev = particle;
        if (!(sprite->tag & 4)) {
            slot = sprite->wheel; /* BodyWheel.sprites: the wheel's pending sprite list */
            sprite->next = (ParticleSprite *)slot->sprites;
            slot->sprites = (SceneObject *)sprite;
        }
    }
    TaskSetNext(gCurrentTask->callback, 1);
}
