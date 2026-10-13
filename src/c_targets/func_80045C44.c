/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    float x, y, z;
} Vec3f;

typedef struct {
    float x, z;
} Vec2f;

typedef struct {
    u8 unk0[0x34];
    s32 unk34;
    u8 unk38[0x40 - 0x38];
    s32 index;
} Racer;

typedef struct {
    u8 unk0[0x34];
    Vec2f *pathA;
    Vec2f *pathB;
    s32 *dist;
} Course;

typedef struct {
    u32 flags;
    u8 unk4[0xC];
} Cell; /* 16 bytes */

extern Vec3f D_80088340;
extern Vec3f D_8008834C;
extern Vec3f *D_8009040C;
extern Vec3f *D_80095780;
extern s32 D_80102284;
extern Course *D_801038B0;
extern Cell *D_80103AFC;
extern Racer *D_80105FA8;
extern void func_80000470(Racer *);
extern s32 func_800460BC(float, float, s32, s32, s32);
extern float func_800468B8(void);
extern s32 func_800468D8(s32);
extern s32 func_80048CA4(float, float, s32);

/* Pick a spot ahead of the lead racer: walk 40 path points ahead in steps of
   10 (tracking the grid cell via func_80048CA4), then try a randomised point
   near the right edge and, if func_800460BC accepts it, one near the left
   edge a random distance further on. Returns 0 when too far ahead or when the
   first placement fails. */
s32 func_80045C44(s32 arg0)
{
    Racer *r;
    s32 i;
    s32 cell;
    s32 end;
    s32 flag;
    float s;

    r = D_80105FA8;
    func_80000470(r);
    i = r->index;
    cell = r->unk34;
    end = i + 40;
    do {
        i += 10;
        cell = func_80048CA4((D_80095780[i].x + D_8009040C[i].x) * 0.5f, (D_80095780[i].z + D_8009040C[i].z) * 0.5f, cell);
    } while (i < end);
    if (D_801038B0->dist[i] > D_80102284 + 0x1900) {
        return 0;
    }
    flag = D_80103AFC[cell].flags & 2;
    D_8008834C.x = D_8009040C[i].x - D_80095780[i].x;
    D_8008834C.z = D_8009040C[i].z - D_80095780[i].z;
    D_80088340.x = D_8008834C.x * 0.4f;
    D_80088340.z = D_8008834C.z * 0.4f;
    if (flag) {
        D_8008834C.x = D_8008834C.x * 0.1f;
        D_8008834C.z = D_8008834C.z * 0.1f;
    } else {
        D_8008834C.x = (D_801038B0->pathA[i].x - D_80095780[i].x) * 0.25f;
        D_8008834C.z = (D_801038B0->pathA[i].z - D_80095780[i].z) * 0.25f;
    }
    D_8008834C.x -= D_80088340.x;
    D_8008834C.z -= D_80088340.z;
    s = func_800468B8();
    D_8008834C.x = s * D_8008834C.x + D_80088340.x + D_80095780[i].x;
    D_8008834C.z = s * D_8008834C.z + D_80088340.z + D_80095780[i].z;
    if (func_800460BC(D_8008834C.x, D_8008834C.z, cell, arg0, 1) == 0) {
        return 0;
    }
    i += func_800468D8(1);
    D_8008834C.x = D_8009040C[i].x - D_80095780[i].x;
    D_8008834C.z = D_8009040C[i].z - D_80095780[i].z;
    D_80088340.x = D_8008834C.x * 0.4f;
    D_80088340.z = D_8008834C.z * 0.4f;
    if (flag) {
        D_8008834C.x = D_8008834C.x * 0.1f;
        D_8008834C.z = D_8008834C.z * 0.1f;
    } else {
        D_8008834C.x = (D_801038B0->pathB[i].x - D_8009040C[i].x) * 0.25f;
        D_8008834C.z = (D_801038B0->pathB[i].z - D_8009040C[i].z) * 0.25f;
    }
    D_8008834C.x += D_80088340.x;
    D_8008834C.z += D_80088340.z;
    s = func_800468B8();
    D_80088340.x = s * D_8008834C.x + D_8009040C[i].x - D_80088340.x;
    D_80088340.z = s * D_8008834C.z + D_8009040C[i].z - D_80088340.z;
    return func_800460BC(D_80088340.x, D_80088340.z, cell, arg0, 1);
}
