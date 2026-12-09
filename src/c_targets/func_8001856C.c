/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    float x, y, z;
} Vec3f;

typedef struct {
    s32 angle[3];
    float mtx[4][3];
    Vec3f eye;
} Camera; /* 0x48 bytes */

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
    Vec3f pos;
    u8 unk3C[0x54 - 0x3C];
    Bounds *model; /* read here only for its x/z extents */
} SceneObject;

typedef struct {
    u8 unk0[0x10];
    SceneObject *body;
    u8 unk14[0x34 - 0x14];
    s32 section;
    u8 unk38[0x70 - 0x38];
    Vec3f pos;
    u8 unk7C[0x2F4 - 0x7C];
} Record80103BF0; /* 0x2F4 bytes */

extern s32 gNumRacers;
extern Record80103BF0 gRacers[];
extern Camera *gCamera;
extern s32 TrackSectionAt(float, float, s32);
extern s32 ObjFindNearestAt(float x, float z, s32 *key, u32 **out, s32 unused, s32 slot);

/* For each of the gNumRacers records: refresh its track section from its
   x/z, then move its body object towards gCamera's eye x/z, limited per
   axis to 0.8 of the body model's bounds, and re-resolve the body's cell,
   remembering the previous cell when it changes. */
void RacerUpdateCells(s32 slot)
{
    s32 unset; /* passed uninitialized (retail never sets s6) */
    s32 i;
    Record80103BF0 *rec;
    SceneObject *f;
    float dx;
    float dz;
    u32 *cell;
    s32 key;

    for (i = 0; i < gNumRacers; i++) {
        rec = &gRacers[i];
        rec->section = TrackSectionAt(rec->pos.x, rec->pos.z, rec->section);
        f = rec->body;
        dx = gCamera->eye.x - f->pos.x;
        dz = gCamera->eye.z - f->pos.z;
        if (dx > 0.0f) {
            if (dx > f->model->maxX * -0.8f) {
                dx = f->model->maxX * -0.8f;
            }
        } else if (dx < f->model->maxX * 0.8f) {
            dx = f->model->maxX * 0.8f;
        }
        if (dz > 0.0f) {
            if (dz > f->model->maxZ * -0.8f) {
                dz = f->model->maxZ * -0.8f;
            }
        } else if (dz < f->model->maxZ * 0.8f) {
            dz = f->model->maxZ * 0.8f;
        }
        dx += f->pos.x;
        dz += f->pos.z;
        cell = f->cell;
        key = rec->section;
        ObjFindNearestAt(dx, dz, &key, &f->cell, unset, slot);
        if (cell != f->cell) {
            f->prevCell = cell;
        }
    }
}
