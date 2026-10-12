/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    u8 unk0[4];
    float maxX;
    u8 unk8[4];
    float maxZ;
} Bounds;

typedef struct {
    u8 unk0[8];
    u32 *prevCell;
    u8 unkC[4];
    u32 *cell;
    u8 unk14[0x30 - 0x14];
    float x;
    float unk34;
    float z;
    u8 unk3C[0x54 - 0x3C];
    Bounds *bounds;
} Follower;

typedef struct {
    u8 unk0[0x10];
    Follower *follower;
    u8 unk14[0x34 - 0x14];
    s32 key;
    u8 unk38[0x70 - 0x38];
    float x;
    float unk74;
    float z;
    u8 unk7C[0x2F4 - 0x7C];
} Record80103BF0; /* 0x2F4 bytes */

extern s32 D_80101B1C;
extern Record80103BF0 D_80103BF0[];
extern u8 *D_80100100;
extern s32 func_80048CA4(float, float, s32);
extern s32 func_80040C68(float x, float z, s32 *key, u32 **out, s32 unused, s32 slot);

/* For each of the D_80101B1C records: refresh its lookup key from its x/z,
   then move its follower towards D_80100100's x/z, limited per axis to
   0.8 of the follower's bounds, and re-resolve the follower's cell,
   remembering the previous cell when it changes. */
void func_8001856C(s32 slot)
{
    s32 unset; /* passed uninitialized (retail never sets s6) */
    s32 i;
    Record80103BF0 *rec;
    Follower *f;
    float dx;
    float dz;
    u32 *cell;
    s32 key;

    for (i = 0; i < D_80101B1C; i++) {
        rec = &D_80103BF0[i];
        rec->key = func_80048CA4(rec->x, rec->z, rec->key);
        f = rec->follower;
        dx = *(float *)(D_80100100 + 0x3C) - f->x;
        dz = *(float *)(D_80100100 + 0x44) - f->z;
        if (dx > 0.0f) {
            if (dx > f->bounds->maxX * -0.8f) {
                dx = f->bounds->maxX * -0.8f;
            }
        } else if (dx < f->bounds->maxX * 0.8f) {
            dx = f->bounds->maxX * 0.8f;
        }
        if (dz > 0.0f) {
            if (dz > f->bounds->maxZ * -0.8f) {
                dz = f->bounds->maxZ * -0.8f;
            }
        } else if (dz < f->bounds->maxZ * 0.8f) {
            dz = f->bounds->maxZ * 0.8f;
        }
        dx += f->x;
        dz += f->z;
        cell = f->cell;
        key = rec->key;
        func_80040C68(dx, dz, &key, &f->cell, unset, slot);
        if (cell != f->cell) {
            f->prevCell = cell;
        }
    }
}
