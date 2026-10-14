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

extern void func_80043EBC(s32, s32);
extern float func_80046738(void);
extern void func_8004C4AC(Sprite *);
extern void func_8004C658(Sprite *);
extern s32 D_8006DA10;
extern u32 D_8007F95C;
extern Particle *D_800928E4;
extern s32 D_800969AC;
extern s32 D_80096A34;
extern s32 D_80101B1C;
extern Racer D_80103C00[];
extern s32 *D_80106000;
extern Particle *D_80106720;

/* Clear the per-racer slot flags, then advance every live particle by the
   frame time and free the ones whose sprite animation finished or whose
   timers ran out. Retail shares one register between the slot counter and
   `kill`, and another between `slot` and the sprite's group; the source
   reuses those variables to reproduce that. */
void func_8003C2A8(void)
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

    dt = D_800969AC;
    for (i = 0; i < D_80101B1C; i++) {
        slot = (Slot *)(D_80103C00[i].data + 0x80);
        for (kill = 3; kill >= 0; kill--) {
            slot->used = 0;
            slot++;
        }
    }
    prev = (Particle *)&D_80106720;
    while ((p = prev->next) != 0) {
        s = p->sprite;
        anim = s->anim;
        kill = 0;
        if (D_8006DA10 == 1) {
            if (s->timer0 < 0 || !(s->owner->flags & D_8007F95C)) {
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
                func_8004C658(s);
            } else {
                func_8004C4AC(s);
            }
            next = p->next;
            free = D_800928E4;
            D_800928E4 = p;
            prev->next = next;
            p->next = free;
            D_80096A34--;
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
                p->x += dt * (func_80046738() * 4.8f);
                p->z += dt * (func_80046738() * 4.8f);
            } else if (!(s->flags & 0x20)) {
                p->x += dt * (func_80046738() * 1.6f);
                p->z += dt * (func_80046738() * 1.6f);
                if (s->flags & 2) {
                    p->vy -= dt * 0.66f;
                } else {
                    p->vy -= dt * 0.22000001f;
                    p->y += dt * (func_80046738() * 3.2f);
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
    func_80043EBC(D_80106000[1], 1);
}
