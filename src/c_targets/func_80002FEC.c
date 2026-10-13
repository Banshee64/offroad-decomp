/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    float x;      /* local offsets */
    float z;
    u8 unk8[0x10 - 0x8];
    float world[3];
    u8 unk1C[0x68 - 0x1C];
} Wheel; /* 0x68 bytes */

typedef struct {
    u8 unk0[0x3C];
    s32 angle[3];
    u8 unk48[0x6C - 0x48];
    float frontY;
    float frontZ;
    u8 unk74[0x78 - 0x74];
    float rearY;
    float rearZ;
} Body;

typedef struct {
    u8 unk0[0x8];
    s32 matrix;
    u8 unkC[0x10 - 0xC];
    Body *body;
    u8 unk14[0x70 - 0x14];
    float pos[3];
    u8 unk7C[0x94 - 0x7C];
    float angle[3];
    u8 unkA0[0x124 - 0xA0];
    Wheel wheel[4];
    u8 unk2C4[0x2F4 - 0x2C4];
} Record80103BF0; /* 0x2F4 bytes */

extern s32 D_80101B1C;
extern Record80103BF0 D_80103BF0[];
extern float *D_8007F8C8; /* 3x4 matrices */
extern s32 func_8002837C(float *);
extern void func_80018848(Record80103BF0 *, Body *);

/* For every racer: place its four wheels in the world through its
   orientation matrix (front pair relative to the body's front axle, rear
   pair to the rear axle), convert its three angles into the body, and
   call func_80018848. */
void func_80002FEC(void)
{
    s32 i;
    Record80103BF0 *r;
    Body *b;
    float *m;
    float t;

    for (i = 0; i < D_80101B1C; i++) {
        r = &D_80103BF0[i];
        b = r->body;
        m = D_8007F8C8 + r->matrix * 12;
        t = m[2] * b->frontY + r->pos[0];
        r->wheel[0].world[0] = m[0] * r->wheel[0].x + m[1] * (r->wheel[0].z - b->frontZ) + t;
        r->wheel[1].world[0] = m[0] * r->wheel[1].x + m[1] * (r->wheel[1].z - b->frontZ) + t;
        t = m[6] * b->frontY + r->pos[1];
        r->wheel[0].world[1] = m[4] * r->wheel[0].x + m[5] * (r->wheel[0].z - b->frontZ) + t;
        r->wheel[1].world[1] = m[4] * r->wheel[1].x + m[5] * (r->wheel[1].z - b->frontZ) + t;
        t = m[10] * b->frontY + r->pos[2];
        r->wheel[0].world[2] = m[8] * r->wheel[0].x + m[9] * (r->wheel[0].z - b->frontZ) + t;
        r->wheel[1].world[2] = m[8] * r->wheel[1].x + m[9] * (r->wheel[1].z - b->frontZ) + t;
        t = m[2] * b->rearY + r->pos[0];
        r->wheel[2].world[0] = m[0] * r->wheel[2].x + m[1] * (r->wheel[2].z - b->rearZ) + t;
        r->wheel[3].world[0] = m[0] * r->wheel[3].x + m[1] * (r->wheel[3].z - b->rearZ) + t;
        t = m[6] * b->rearY + r->pos[1];
        r->wheel[2].world[1] = m[4] * r->wheel[2].x + m[5] * (r->wheel[2].z - b->rearZ) + t;
        r->wheel[3].world[1] = m[4] * r->wheel[3].x + m[5] * (r->wheel[3].z - b->rearZ) + t;
        t = m[10] * b->rearY + r->pos[2];
        r->wheel[2].world[2] = m[8] * r->wheel[2].x + m[9] * (r->wheel[2].z - b->rearZ) + t;
        r->wheel[3].world[2] = m[8] * r->wheel[3].x + m[9] * (r->wheel[3].z - b->rearZ) + t;
        b->angle[0] = func_8002837C(&r->angle[0]);
        b->angle[1] = func_8002837C(&r->angle[1]);
        b->angle[2] = func_8002837C(&r->angle[2]);
        func_80018848(r, b);
    }
}
