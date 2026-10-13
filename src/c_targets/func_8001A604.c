/* kmc-flags: -g */
#include "offroad_types.h"

#define ABS(x) ((x) < 0 ? -(x) : (x))

typedef struct {
    float unk0;
    u8 pad4[0x20 - 4];
    float unk20;
    u8 pad24[0x68 - 0x24];
} Wheel; /* 0x68 bytes */

typedef struct Obj Obj;
struct Obj {
    u8 pad0[0x3C];
    s32 rotX;
    u8 pad40[0x4];
    s32 rotZ;
    u8 pad48[0x98];
    s32 unkE0;
}; /* 0xE4 bytes */

typedef struct Player Player;
struct Player {
    u32 flags;
    u8 pad4[0xC];
    Obj *obj;
    void *callback;
    u8 pad18[0x68];
    float unk80;
    u8 pad84[0x1C];
    float unkA0;
    u8 padA4[0x4];
    float unkA8;
    u8 padAC[0x64];
    float unk110;
    u8 pad114[0x1E0];
}; /* 0x2F4 bytes */

#define WHEEL(p, i) ((Wheel *)((u8 *)(p) + 0x138) + (i))

extern float D_80087500;
extern s32 D_8006D9DC;
extern u32 D_8006D068;
extern s32 D_8010227C[];
extern float func_80042A30(float);
extern float func_80046888(void);
extern s32 func_8003142C(Player *);
extern u32 *func_80043CF0(void (*)(void), u32);
extern void func_8002601C(void), func_8004CF78(void);

/* Crash setup (flipping variant): like func_8001A998, derives a tumble
   strength k from speed (unk80) and wheel sink, sets the roll rate toward
   the nearest a*360 degrees (unkA0), a randomly signed pitch rate (unkA8)
   and the target roll (unk110), then switches the player to the crash
   handler func_8002601C and, for human players, starts func_8004CF78. */
void func_8001A604(Player *p, s32 a, s32 b)
{
    Obj *obj = p->obj;
    float k;
    float min;
    float v;
    float ang;
    s32 i;
    s32 pad;

    if (p->unk80 > 0.0f) {
        k = (p->unk80 + p->unk80) * 1.21212113f;
    } else {
        k = 0.0f;
    }
    min = D_80087500;
    for (i = 0; i < 4; i++) {
        v = WHEEL(p, i)->unk0 - WHEEL(p, i)->unk20;
        if (v < min) {
            min = v;
        }
    }
    v = 0.0f;
    while (v < min) {
        k += 1.0f;
        v += 0.825000048f;
        min -= v;
    }
    k = func_80042A30(k - 20.0f);
    ang = (obj->rotX - obj->unkE0) * 8.381903e-8f;
    if (ang < -180.0f) {
        ang += 360.0f;
    }
    if (ang > 180.0f) {
        ang -= 360.0f;
    }
    ang += a * 360.0f;
    if (ang < 0.0f) {
        ang += 22.5f;
    } else {
        ang -= 22.5f;
    }
    p->unkA0 = ang * 0.017453292f * k;
    if (func_80046888() < 0.0f)
        v = -1.0f;
    else v = 1.0f;
    ang = obj->rotZ * -0.75f * 1.4629181e-9f;
    p->unkA8 = (ang + b * v * 2.0f * 3.1415927f) * k;
    if (a >= 0) {
        p->unk110 = -((a - 1) * 360.0f);
    } else {
        p->unk110 = -((-a - 1) * 360.0f);
    }
    p->callback = func_8002601C;
    p->flags |= 0x20;
    if (p->flags & 2) {
        pad = func_8003142C(p);
        D_8006D9DC |= 0x2000;
        if (D_8010227C[pad] == 0) {
            func_80043CF0(func_8004CF78, 0xC00)[5] = pad;
        }
        D_8006D068 &= 0xBF8FFFFF;
    }
}
