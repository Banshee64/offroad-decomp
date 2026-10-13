/* kmc-flags: -g */
#include "offroad_types.h"

#define ABS(x) ((x) < 0 ? -(x) : (x))

typedef struct {
    u8 unk0[0x14];
    float unk14;
} Model;

typedef struct {
    u8 unk0[0x28];
    s32 lap[2];
    float x;
    float y;
    float z;
    u8 unk3C[0x54 - 0x3C];
    Model *model;
} Object;

typedef struct {
    u8 unk0[0x10];
    Object *object;
    u8 unk14[0x54 - 0x14];
    s32 progress;
    u8 unk58[0x5C - 0x58];
    float lateral;
    u8 unk60[0x2F4 - 0x60];
} Racer; /* 0x2F4 bytes */

typedef struct {
    u8 unk0[0x8];
    Object *target;
    u8 unkC[0x14 - 0xC];
    u32 flags;
    u8 unk18[0x30 - 0x18];
    float x;
    float y;
    float z;
} Marker;

extern u32 *D_80106000; /* current scheduler context */
extern Marker *D_80096350[];
extern Racer *D_800D5508[];
extern Object *D_80105F18[];
extern s32 D_800D5310[];
extern Racer D_80103BF0[];
extern void func_80043EBC(u32 callback, s32 delay);

/* HUD task for player context word 5: for each of the four markers, show
   it above its racer's object (flag 4) when that racer is within 32000 of
   the player's leader and not lapped, else place it on the progress strip
   by lateral offset, fading with distance (flag 1). */
void func_8003C7E8(void)
{
    s32 p = D_80106000[5];
    s32 i;
    Marker *m;
    Racer *r;
    Object *o;

    for (i = 0; i < 4; i++) {
        m = D_80096350[i];
        if (m == 0) {
            continue;
        }
        r = D_800D5508[i];
        o = r->object;
        if (!(o->lap[p] > (D_80105F18[p]->lap[p] >> 1))
            && ABS(r->progress - D_80103BF0[D_800D5310[p]].progress) < 32000) {
            m->flags = (m->flags | 1) & ~4;
            m->z = ABS(D_80103BF0[D_800D5310[p]].progress - r->progress) * 3.12500015e-05f;
        } else {
            m->flags = (m->flags & ~1) | 4;
        }
        if (m->flags & 4) {
            m->x = o->x;
            m->y = o->y + o->model->unk14 + 64.0f;
            m->z = o->z;
            m->target = o;
        } else {
            m->x = (r->lateral - D_80103BF0[D_800D5310[p]].lateral + 1.0f) * 256.0f;
            m->y = 384.0f;
            m->z = m->z * 0.85f + ABS(D_80103BF0[D_800D5310[p]].progress - r->progress) * 4.68750022e-06f;
            m->target = 0;
        }
    }
    func_80043EBC(D_80106000[1], 1);
}
