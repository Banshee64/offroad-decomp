/* Parked non-matching draft (2026-10-15): asm_diff penalty 835.
 * Only the header differs: retail loads `total` before the three adds and
 * fills the guard's delay slot with `prop += left`; here sched1 moves the
 * load next to `left = total - left`. D_800880BC/C4 are one struct global
 * (stores through r alias them), the task selection calls func_80043CF0
 * in both arms, and the tag is written lap | 0x8000 | left << 24. */
/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    float x, y, z;
} Vec3f;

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
    u8 unk0[0x14];
    float height;
} Model;

typedef struct {
    u32 flags;
    Model *model;
    s32 unk8;
    s32 ident;
    s32 unk10;
    float x;
    float y;
    float z;
    s32 unk20;
} Prop; /* 0x24 bytes */

typedef struct Sound Sound;
struct Sound {
    u8 unk0[4];
    Sound *next;
    u8 unk8[0x14 - 0x8];
    u32 flags;
    s32 tag;
    u32 kind;
    u8 unk20[0x58 - 0x20];
    struct Task *task;
};

typedef struct Task {
    u8 unk0[0x14];
    Sound *sound;
    s32 owner;
} Task;

typedef struct {
    u8 unk0[0x60];
    float grip;
} Tyre;

typedef struct {
    u32 flags;
    u8 unk4[0x6C - 0x4];
    Tyre *tyre;
    u8 unk70[0x7C - 0x70];
    float vx;
    u8 unk80[0x84 - 0x80];
    float vz;
    float bx;
    u8 unk8C[0x90 - 0x8C];
    float bz;
    u8 unk94[0xF8 - 0x94];
    s32 id;
    u8 unkFC[0x2C0 - 0xFC];
    s32 boosted;
} Racer;

extern s32 *D_80090490;
extern u32 D_80101F90[];
extern float D_8015E5D8;
extern Bounds *D_8012C264;
extern float D_80103948;
extern float D_8010010C;
extern Vec3f D_80088130[4];
extern Vec3f D_800880BC; /* push-back velocity */
extern float D_800880F0, D_800880F4;
extern float D_800880F8, D_800880FC, D_80088100, D_80088104;
extern float D_80088108, D_8008810C, D_80088110, D_80088114;
extern float D_80088118, D_8008811C;
extern float D_80088120, D_80088124, D_80088128, D_8008812C;
extern s32 D_80101F5C;
extern s32 D_8006DA10;
extern s32 D_80102058;
extern s32 D_8010389C[];
extern s32 D_801001AC[];
extern s32 D_801001BC[];
extern Sound *D_800970B4;
extern u32 D_8007F96C;
extern u32 D_8007F954;
extern s32 D_80086A30[];
extern s32 D_8012C2D4;
extern float func_80042A30(float);
extern Task *func_80043CF0(void (*)(void), u32);
extern void func_80049910(void);
extern void func_8004976C(void);
extern void func_800495D0(u32, u32);
extern void func_80046B78(Racer *);
extern s32 func_80018160(s32, s32, s32);

/* Test the racer at `pos` against the track props: a prop whose collision
   bit is clear, within reach and not below the car, inside the car's
   footprint (the rotated bounds corners split into two triangles) is hit.
   A hit pushes the racer back, starts the prop's sound task (or marks the
   prop) and plays the prop's crash sound for the player. Returns 4 on a
   hit, else 0. */
s32 func_8000AB34(Racer *r, Vec3f *pos)
{
    s32 *p;
    Prop *prop;
    Model *model;
    Sound *snd;
    Task *task;
    s32 result;
    s32 ready;
    s32 total;
    s32 n1;
    s32 n2;
    s32 n3;
    s32 count;
    s32 left;
    s32 id;
    s32 j;
    s32 d;
    u32 tag;
    float dx;
    float dz;
    float k;

    result = 0;
    ready = 0;
    p = D_80090490;
    left = *p++;
    n1 = *p++;
    n2 = *p++;
    n3 = *p++;
    count = *p++;
    p++;
    total = *p++;
    prop = (Prop *)p;
    left += n1;
    left += n2;
    left += n3;
    prop += left;
    left = total - left;
    for (count--; count != -1; prop++, count--) {
        if (prop->flags & 0x04000000) {
            model = ((Model **)prop->model)[2];
        } else {
            model = prop->model;
        }
        id = (s16)(prop->ident >> 16);
        left--;
        if (D_80101F90[(u32)id >> 5] & (1 << (id & 0x1F))) {
            continue;
        }
        dz = prop->z - pos->z;
        dx = prop->x - pos->x;
        if (dz * dz + dx * dx >= D_8015E5D8) {
            continue;
        }
        if (prop->y + model->height < pos->y) {
            continue;
        }
        if (!ready) {
            D_80088130[0].x = D_8012C264->x1 * 1.25f * D_80103948 + D_8012C264->z1 * 1.1f * D_8010010C;
            D_80088130[0].z = D_8012C264->x1 * 1.25f * -D_8010010C + D_8012C264->z1 * 1.1f * D_80103948;
            D_80088130[1].x = D_8012C264->x0 * 1.25f * D_80103948 + D_8012C264->z1 * 1.1f * D_8010010C;
            D_80088130[1].z = D_8012C264->x0 * 1.25f * -D_8010010C + D_8012C264->z1 * 1.1f * D_80103948;
            D_80088130[2].x = D_8012C264->x0 * 1.25f * D_80103948 + D_8012C264->z0 * 1.1f * D_8010010C;
            D_80088130[2].z = D_8012C264->x0 * 1.25f * -D_8010010C + D_8012C264->z0 * 1.1f * D_80103948;
            D_80088130[3].x = D_8012C264->x1 * 1.25f * D_80103948 + D_8012C264->z0 * 1.1f * D_8010010C;
            D_80088130[3].z = D_8012C264->x1 * 1.25f * -D_8010010C + D_8012C264->z0 * 1.1f * D_80103948;
            D_800880F8 = D_80088130[1].x - D_80088130[0].x;
            D_800880FC = D_80088130[1].z - D_80088130[0].z;
            ready = 1;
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
                continue;
            }
        }
        k = (2.25f - r->tyre->grip) * -0.15f;
        result = 4;
        D_80088118 = k;
        if (r->boosted != 0) {
            D_80088118 = k * 0.5f;
        }
        D_800880BC.x = r->vx * D_80088118;
        D_800880BC.z = r->vz * D_80088118;
        r->vx += D_800880BC.x;
        r->vz += D_800880BC.z;
        tag = (D_80101F5C << 16) | 0x8000 | (left << 24);
        left = 0;
        r->bx = D_800880BC.x;
        r->bz = D_800880BC.z;
        for (j = 0; j < D_8006DA10; j++) {
            d = D_80101F5C - D_8010389C[j];
            d = (d < 0) ? d + D_80102058 : d;
            if (D_801001BC[j] + D_801001AC[j] >= d) {
                left = j + 1;
                break;
            }
        }
        if (left != 0) {
            for (snd = D_800970B4; snd != 0; snd = snd->next) {
                if (snd->tag == tag) {
                    break;
                }
            }
            if (snd != 0) {
                if (snd->flags & 4) {
                    task = func_80043CF0(func_8004976C, 0x2800);
                } else {
                    task = func_80043CF0(func_80049910, 0x2800);
                }
                if (task != 0) {
                    D_80101F90[(u32)id >> 5] |= 1 << (id & 0x1F);
                    task->sound = snd;
                    task->owner = r->id;
                    snd->task = task;
                    snd->flags |= D_8007F96C;
                } else {
                    func_800495D0(prop->ident, r->id);
                }
                if (r->flags & 2) {
                    id = snd->kind & D_8007F954;
                    if ((u32)id < 13) {
                        func_80046B78(r);
                        func_80018160(D_80086A30[id], D_8012C2D4, 0xFF);
                    }
                }
                continue;
            }
        }
        func_800495D0(prop->ident, r->id);
    }
    return result;
}
