/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    float x, y, z;
} Vec3f;

typedef struct {
    u8 unk00[0x50];
    s32 cell;
    u8 unk54[0x64 - 0x54];
    s32 unk64;
} Wheel; /* 0x68 bytes */

typedef struct {
    u32 flags;
    u32 type;
    s32 index;
    u8 unkC[0x5C - 0xC];
    float unk5C;
    u8 unk60[0x74 - 0x60];
    float y;
    u8 unk78[0x7C - 0x78];
    float vx;
    float vy;
    float vz;
    u8 unk88[0x9C - 0x88];
    float pitch;
    float unkA0;
    u8 unkA4[0xC8 - 0xA4];
    s32 unkC8;
    u8 unkCC[0x124 - 0xCC];
    Wheel wheel[4];
    s32 unk2C4;
} Racer;

typedef struct {
    float unk00;
    float x1;
    float unk08;
    float z0;
    float x0;
    float y;
    float z1;
} Bounds;

typedef struct {
    u32 flags;
    u8 unk4[0xC];
} Cell;

extern float (*D_8007F8C8)[3][4];
extern Bounds *D_8012C264;
extern Cell *D_80103AFC;
typedef struct {
    Vec3f pos;
    Vec3f normal;
} Probe;

extern Probe D_80088130;
extern float D_80088118;
extern float D_80105EA8;
extern float func_80040AF0(float, float, s32 *, Vec3f *, s32 *);
extern s32 func_80017F10(s32, Racer *, s32);
extern void func_8001A604(Racer *, s32, s32);

/* Keeps the body's front or rear corners (by pitch, else by r->unk5C) out of
   the ground: for the corner over each of two wheel cells flagged 2, the
   car-type matrix rotates the bounds corner (D_8012C264) to a world point;
   if func_80040AF0 finds ground above it, the racer is pushed up, its
   vertical speed is bounced and damped and 0x40 is returned. */
s32 func_8000FC1C(Racer *r, Vec3f *pos)
{
    float (*m)[4];
    s32 side;
    s32 cell;
    s32 unk;
    float d;

    unk = 0;
    if (r->unkC8 != 0) {
        return 0;
    }
    m = D_8007F8C8[r->index];
    if (r->pitch < -59652324.0f) {
        side = 0;
    } else if (r->pitch > 59652324.0f) {
        side = 1;
    } else if (r->unk5C >= 0.5f) {
        side = 0;
    } else {
        side = 1;
    }
    cell = r->wheel[side].cell;
    if (D_80103AFC[cell].flags & 2) {
        if (side) {
            D_80088130.pos.x = D_8012C264->x1 * m[0][0] + D_8012C264->y * m[0][1] + D_8012C264->z1 * m[0][2] + pos->x;
            D_80088130.pos.y = D_8012C264->x1 * m[1][0] + D_8012C264->y * m[1][1] + D_8012C264->z1 * m[1][2] + pos->y;
            D_80088130.pos.z = D_8012C264->x1 * m[2][0] + D_8012C264->y * m[2][1] + D_8012C264->z1 * m[2][2] + pos->z;
        } else {
            D_80088130.pos.x = D_8012C264->x0 * m[0][0] + D_8012C264->y * m[0][1] + D_8012C264->z1 * m[0][2] + pos->x;
            D_80088130.pos.y = D_8012C264->x0 * m[1][0] + D_8012C264->y * m[1][1] + D_8012C264->z1 * m[1][2] + pos->y;
            D_80088130.pos.z = D_8012C264->x0 * m[2][0] + D_8012C264->y * m[2][1] + D_8012C264->z1 * m[2][2] + pos->z;
        }
        d = func_80040AF0(D_80088130.pos.x, D_80088130.pos.z, &cell, &D_80088130.normal, &unk);
        if (d != 1.1754942e-38f) {
            d -= D_80088130.pos.y;
            if (d < 0.0f) {
                func_80017F10(0x2EE, r, 0xFF);
                r->y += D_80105EA8 * r->vy + d;
                pos->y += d;
                if (r->vy > 0.0f) {
                    r->vy *= -0.25f;
                }
                D_80088118 = 0.6f;
                if (r->wheel[3].unk64 != 0) {
                    D_80088118 = 0.70000005f;
                }
                r->vy -= 33.0f;
                r->vx *= D_80088118;
                r->vz *= D_80088118;
                if (r->flags & 0x20) {
                    func_8001A604(r, 1, 0);
                } else if (r->unkA0 > -0.05235988f) {
                    r->unkA0 = -0.05235988f;
                }
                return 0x40;
            }
        }
    }
    cell = r->wheel[side + 2].cell;
    if (D_80103AFC[cell].flags & 2) {
        if (side) {
            D_80088130.pos.x = D_8012C264->x1 * m[0][0] + D_8012C264->y * m[0][1] + D_8012C264->z0 * m[0][2] + pos->x;
            D_80088130.pos.y = D_8012C264->x1 * m[1][0] + D_8012C264->y * m[1][1] + D_8012C264->z0 * m[1][2] + pos->y;
            D_80088130.pos.z = D_8012C264->x1 * m[2][0] + D_8012C264->y * m[2][1] + D_8012C264->z0 * m[2][2] + pos->z;
        } else {
            D_80088130.pos.x = D_8012C264->x0 * m[0][0] + D_8012C264->y * m[0][1] + D_8012C264->z0 * m[0][2] + pos->x;
            D_80088130.pos.y = D_8012C264->x0 * m[1][0] + D_8012C264->y * m[1][1] + D_8012C264->z0 * m[1][2] + pos->y;
            D_80088130.pos.z = D_8012C264->x0 * m[2][0] + D_8012C264->y * m[2][1] + D_8012C264->z0 * m[2][2] + pos->z;
        }
        d = func_80040AF0(D_80088130.pos.x, D_80088130.pos.z, &cell, &D_80088130.normal, &unk);
        if (d != 1.1754942e-38f) {
            d -= D_80088130.pos.y;
            if (d < 0.0f) {
                func_80017F10(0x2EE, r, 0xFF);
                r->y += D_80105EA8 * r->vy + d;
                pos->y += d;
                if (r->vy > 0.0f) {
                    r->vy *= -0.25f;
                }
                D_80088118 = 0.6f;
                if (r->wheel[3].unk64 != 0) {
                    D_80088118 = 0.70000005f;
                }
                r->vy -= 33.0f;
                r->vx *= D_80088118;
                r->vz *= D_80088118;
                if (r->flags & 0x20) {
                    func_8001A604(r, 1, 0);
                } else if (r->unkA0 > -0.05235988f) {
                    r->unkA0 = -0.05235988f;
                }
                return 0x40;
            }
        }
    }
    return 0;
}
