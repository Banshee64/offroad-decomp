/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    float x, y, z;
} Vec3f;

typedef struct {
    u32 flags;
    u8 unk4[0x3C - 0x4];
    s32 prev;
    s32 index;
    u8 unk44[0x50 - 0x44];
    s32 base;
    s32 progress;
    u8 unk58[0x68 - 0x58];
    s32 unk68;
    u8 unk6C[0x70 - 0x6C];
    float x;
    float unk74;
    float z;
    Vec3f vel;
    u8 unk88[0x98 - 0x88];
    float heading;
} Racer;

typedef struct {
    u8 unk0[0x3C];
    s32 *table;
    s32 base;
} Course;

extern s32 D_80087FC0;
extern s32 D_80087FC4;
extern float D_80087FC8;
extern Vec3f D_80087FCC;
extern Vec3f D_80087FD8;
extern Vec3f *D_8009040C;
extern Vec3f *D_80095780;
extern s32 D_80096A8C;
extern s32 D_80102284;
extern Course *D_801038B0;
extern float func_80000450(Vec3f *, Vec3f *);
extern void func_80000874(Racer *);
extern void func_80000904(Racer *);
extern s32 func_8002837C(float *);
extern s32 func_800371A8(Racer *);
extern void func_800371F4(Racer *);
extern float func_8004239C(s32, float *);
extern s32 func_80042868(float, float);

/* Track the racer against path points D_80087FC4 (current) and D_80087FC0
   (previous), using the edge arrays D_8009040C/D_80095780. Updates the
   facing and direction flags (0x100, 0x800), advances to the next point when
   the racer passes the current one (firing the lap checks), and sets
   progress = base + distance along the segment, capped at its table length.
   D_80087FCC/D_80087FD8 are scratch vectors; only x and z are used. */
void func_80000A94(Racer *r)
{
    float len;
    s32 i;
    s32 j;
    s32 cur;
    s32 prev;

    i = r->index;
    j = r->prev;
    D_80087FCC.x = D_8009040C[i].z - D_80095780[i].z;
    D_80087FCC.z = D_80095780[i].x - D_8009040C[i].x;
    D_80087FC4 = i;
    D_80087FC0 = j;
    if (!(r->flags & 0x30)) {
        D_80087FD8.x = func_8004239C(func_8002837C(&r->heading), &D_80087FD8.z);
        if (func_80000450(&D_80087FCC, &D_80087FD8) > 0.0f) {
            r->flags |= 0x100;
        } else {
            r->flags &= ~0x100;
        }
    }
    if (func_80000450(&D_80087FCC, &r->vel) > 0.0f) {
        D_80087FCC.x = D_80095780[D_80087FC0].z - D_8009040C[D_80087FC0].z;
        D_80087FCC.z = D_8009040C[D_80087FC0].x - D_80095780[D_80087FC0].x;
        D_80087FD8.x = r->x - D_8009040C[D_80087FC0].x;
        D_80087FD8.z = r->z - D_8009040C[D_80087FC0].z;
        r->flags |= 0x800;
    } else {
        D_80087FD8.x = r->x - D_80095780[D_80087FC4].x;
        D_80087FD8.z = r->z - D_80095780[D_80087FC4].z;
        r->flags &= ~0x800;
    }
    if ((D_80087FC8 = func_80000450(&D_80087FCC, &D_80087FD8)) < 0.0f) {
        func_80000904(r);
        func_80000874(r);
        prev = r->prev;
        cur = r->index;
        D_80087FC4 = cur;
        D_80087FC0 = prev;
        r->base = D_801038B0->table[prev] + D_801038B0->base;
        if (r->unk68 < 0) {
            if (r->base == D_80096A8C) {
                func_800371A8(r);
            }
        } else if (r->base == D_80102284 && func_800371A8(r) != 0) {
            func_800371F4(r);
        }
    }
    D_80087FD8.x = D_8009040C[D_80087FC0].x + D_80095780[D_80087FC0].x;
    D_80087FD8.z = D_8009040C[D_80087FC0].z + D_80095780[D_80087FC0].z;
    D_80087FCC.x = ((D_8009040C[D_80087FC4].x + D_80095780[D_80087FC4].x) - D_80087FD8.x) * 0.5f;
    D_80087FCC.z = ((D_8009040C[D_80087FC4].z + D_80095780[D_80087FC4].z) - D_80087FD8.z) * 0.5f;
    D_80087FD8.x = r->x - D_80087FD8.x * 0.5f;
    D_80087FD8.z = r->z - D_80087FD8.z * 0.5f;
    D_80087FCC.x = func_8004239C(func_80042868(D_80087FCC.x, D_80087FCC.z), &D_80087FCC.z);
    D_80087FC8 = D_80087FCC.x * D_80087FD8.x + D_80087FCC.z * D_80087FD8.z;
    len = D_801038B0->table[D_80087FC4] - D_801038B0->table[D_80087FC0];
    if (len < D_80087FC8) {
        D_80087FC8 = len;
    }
    r->progress = r->base + D_80087FC8;
}
