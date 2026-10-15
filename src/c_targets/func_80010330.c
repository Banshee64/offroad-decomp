/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    float x, y, z;
} Vec3f;

typedef struct {
    u32 flags;
    u8 unk4[0x70 - 0x4];
    float x;
    float y;
    float z;
} Racer;

typedef struct {
    u8 unk0[0x34];
    s32 lap;
} Leader;

typedef struct Pickup Pickup;
struct Pickup {
    u8 unk0[0x4];
    Pickup *next;
    u8 unk8[0x19 - 0x8];
    u8 lap;
    u8 unk1A[0x1C - 0x1A];
    u32 kind;
    u8 unk20[0x30 - 0x20];
    float x;
    float y;
    float z;
};

typedef struct {
    float unk00;
    float x1;
    float unk08;
    float z0;
    float x0;
    float y;
    float z1;
} Bounds;

extern Pickup *D_801067BC;
extern Leader *D_80105FA8[];
extern s32 D_80101B1C;
extern s32 D_80101F5C;
extern float D_8015E5D8;
extern Bounds *D_8012C264;
extern float D_80103948;
extern float D_8010010C;
extern u32 D_8007F954;
extern Vec3f D_80088130[4];
extern float D_800880F0, D_800880F4;
extern float D_800880F8, D_800880FC, D_80088100, D_80088104;
extern float D_80088108, D_8008810C, D_80088110, D_80088114;
extern float D_80088118, D_8008811C;
extern float D_80088120, D_80088124, D_80088128, D_8008812C;
extern float func_80042A30(float);
extern void func_800464AC(Racer *, u32, s32);
extern void func_8004C658(Pickup *);

/* Pickup collection: for each pickup on the racer's lap (within one lap of
   D_80101F5C) and near the racer, tests the pickup position against the
   car's footprint, built once per call as two triangles of the rotated
   bounds corners (scaled up for flag 2), using barycentric coordinates.
   A hit gives the pickup to the racer and frees it; pickups behind the last
   racer's lap are freed. */
void func_80010330(Racer *r)
{
    Pickup *o;
    Pickup *next;
    s32 ready;
    s32 d;
    float dx;
    float dz;
    float sx;
    float sz;

    if (r->flags & 0x20) {
        return;
    }
    o = D_801067BC;
    ready = 0;
    while (o != 0) {
        next = o->next;
        if (o->lap >= D_80105FA8[D_80101B1C - 1]->lap - 1) {
            d = o->lap;
            d -= D_80101F5C;
            if (d < 0) {
                d = D_80101F5C - o->lap;
            }
            if (d < 2) {
                dz = o->z - r->z;
                dx = o->x - r->x;
                if (!(dz * dz + dx * dx >= D_8015E5D8)) {
                    if (!ready) {
                        ready = 1;
                        sx = 1.75f;
                        sz = 1.4f;
                        if (r->flags & 2) {
                            sx = 2.0125f;
                            sz = 1.6099999f;
                        }
                        D_80088130[0].x = sx * D_8012C264->x1 * D_80103948 + sz * D_8012C264->z1 * D_8010010C;
                        D_80088130[0].z = sx * D_8012C264->x1 * -D_8010010C + sz * D_8012C264->z1 * D_80103948;
                        D_80088130[1].x = sx * D_8012C264->x0 * D_80103948 + sz * D_8012C264->z1 * D_8010010C;
                        D_80088130[1].z = sx * D_8012C264->x0 * -D_8010010C + sz * D_8012C264->z1 * D_80103948;
                        D_80088130[2].x = sx * D_8012C264->x0 * D_80103948 + sz * D_8012C264->z0 * D_8010010C;
                        D_80088130[2].z = sx * D_8012C264->x0 * -D_8010010C + sz * D_8012C264->z0 * D_80103948;
                        D_80088130[3].x = sx * D_8012C264->x1 * D_80103948 + sz * D_8012C264->z0 * D_8010010C;
                        D_80088130[3].z = sx * D_8012C264->x1 * -D_8010010C + sz * D_8012C264->z0 * D_80103948;
                        D_800880F8 = D_80088130[1].x - D_80088130[0].x;
                        D_800880FC = D_80088130[1].z - D_80088130[0].z;
                        D_80088100 = D_80088130[3].x - D_80088130[0].x;
                        D_80088104 = D_80088130[3].z - D_80088130[0].z;
                        if (D_800880F8 != 0.0f) {
                            D_80088124 = func_80042A30(D_80088104 * D_800880F8 - D_80088100 * D_800880FC);
                        } else {
                            D_80088124 = func_80042A30(D_80088100);
                        }
                        if (D_80088100 == 0.0f) {
                            D_80088120 = func_80042A30(D_800880F8);
                        } else {
                            D_80088120 = func_80042A30(D_80088104 * D_800880F8 - D_80088100 * D_800880FC);
                        }
                        D_80088108 = D_80088130[3].x - D_80088130[2].x;
                        D_8008810C = D_80088130[3].z - D_80088130[2].z;
                        D_80088110 = D_80088130[1].x - D_80088130[2].x;
                        D_80088114 = D_80088130[1].z - D_80088130[2].z;
                        if (D_80088108 != 0.0f) {
                            D_8008812C = func_80042A30(D_80088114 * D_80088108 - D_80088110 * D_8008810C);
                        } else {
                            D_8008812C = func_80042A30(D_80088110);
                        }
                        if (D_80088110 == 0.0f) {
                            D_80088128 = func_80042A30(D_80088108);
                        } else {
                            D_80088128 = func_80042A30(D_80088114 * D_80088108 - D_80088110 * D_8008810C);
                        }
                    }
                    D_800880F0 = dx - D_80088130[0].x;
                    D_800880F4 = dz - D_80088130[0].z;
                    if (D_800880F8 == 0.0f) {
                        D_8008811C = D_800880F0 * D_80088124;
                    } else {
                        D_8008811C = (D_800880F4 * D_800880F8 - D_800880F0 * D_800880FC) * D_80088124;
                    }
                    if (D_80088100 == 0.0f) {
                        D_80088118 = D_800880F0 * D_80088120;
                    } else {
                        D_80088118 = (D_80088104 * D_800880F0 - D_80088100 * D_800880F4) * D_80088120;
                    }
                    if (D_8008811C < 0.0f || D_80088118 < 0.0f || D_8008811C > 1.0f || D_80088118 > 1.0f) {
                        D_800880F0 = dx - D_80088130[2].x;
                        D_800880F4 = dz - D_80088130[2].z;
                        if (D_80088108 == 0.0f) {
                            D_8008811C = D_800880F0 * D_8008812C;
                        } else {
                            D_8008811C = (D_800880F4 * D_80088108 - D_800880F0 * D_8008810C) * D_8008812C;
                        }
                        if (D_80088110 == 0.0f) {
                            D_80088118 = D_800880F0 * D_80088128;
                        } else {
                            D_80088118 = (D_80088114 * D_800880F0 - D_80088110 * D_800880F4) * D_80088128;
                        }
                        if (D_8008811C < 0.0f || D_80088118 < 0.0f || D_8008811C > 1.0f || D_80088118 > 1.0f) {
                            goto skip;
                        }
                    }
                    func_800464AC(r, o->kind & D_8007F954, 1);
                    func_8004C658(o);
                }
            }
        } else {
            func_8004C658(o);
        }
    skip:
        o = next;
    }
}
