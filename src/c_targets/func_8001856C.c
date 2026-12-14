/* kmc-flags: -g */
#include "offroad_racer.h"

typedef struct {
    s32 angle[3];
    float mtx[4][3];
    RacerVec3 eye;
} Camera; /* 0x48 bytes */

typedef struct {
    u8 unk0[4];
    float minX;
    u8 unk8[4];
    float minZ;
} Bounds;

/* The body's head as this file reads it: SceneObject.slot (0x08) and
 * prevSlot (0x10) hold object pointers here (ObjFindNearestAt's result),
 * not the s32 slots of offroad_scene.h, so the shared header is not used. */
typedef struct RacerBody {
    u8 unk0[8];
    struct SceneObject *prevCell;
    u8 unkC[4];
    struct SceneObject *cell;
    u8 unk14[0x30 - 0x14];
    RacerVec3 pos;
    u8 unk3C[0x54 - 0x3C];
    Bounds *model; /* read here only for its x/z extents */
} SceneObject;

extern s32 gNumRacers;
extern Racer gRacers[];
extern Camera *gCamera;
extern s32 TrackSectionAt(float, float, s32);
extern s32 ObjFindNearestAt(float x, float z, s32 *key, struct SceneObject **out, s32 unused, s32 slot);

/* For each of the gNumRacers records: refresh its track section from its
   x/z, then move its body object towards gCamera's eye x/z, limited per
   axis to 0.8 of the body model's bounds, and re-resolve the body's cell,
   remembering the previous cell when it changes. */
void RacerUpdateCells(s32 slot)
{
    s32 unset; /* passed uninitialized (retail never sets s6) */
    s32 i;
    Racer *racer;
    SceneObject *body;
    float dx;
    float dz;
    struct SceneObject *cell;
    s32 key;

    for (i = 0; i < gNumRacers; i++) {
        racer = &gRacers[i];
        racer->section = TrackSectionAt(racer->pos.x, racer->pos.z, racer->section);
        body = racer->body;
        dx = gCamera->eye.x - body->pos.x;
        dz = gCamera->eye.z - body->pos.z;
        if (dx > 0.0f) {
            if (dx > body->model->minX * -0.8f) {
                dx = body->model->minX * -0.8f;
            }
        } else if (dx < body->model->minX * 0.8f) {
            dx = body->model->minX * 0.8f;
        }
        if (dz > 0.0f) {
            if (dz > body->model->minZ * -0.8f) {
                dz = body->model->minZ * -0.8f;
            }
        } else if (dz < body->model->minZ * 0.8f) {
            dz = body->model->minZ * 0.8f;
        }
        dx += body->pos.x;
        dz += body->pos.z;
        cell = body->cell;
        key = racer->section;
        ObjFindNearestAt(dx, dz, &key, &body->cell, unset, slot);
        if (cell != body->cell) {
            body->prevCell = cell;
        }
    }
}
