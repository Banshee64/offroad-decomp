/* kmc-flags: -g */
#include "offroad_racer.h"
#include "offroad_camera.h"

/* The body's slot (0x08) and prevSlot (0x10) words hold object pointers
 * here: ObjFindNearestAt stores the nearest cell object into prevSlot, and
 * the previous one is kept in slot. They are read through pointer casts. */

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
    RacerBody *body;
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
            if (dx > body->model->min.x * -0.8f) {
                dx = body->model->min.x * -0.8f;
            }
        } else if (dx < body->model->min.x * 0.8f) {
            dx = body->model->min.x * 0.8f;
        }
        if (dz > 0.0f) {
            if (dz > body->model->min.z * -0.8f) {
                dz = body->model->min.z * -0.8f;
            }
        } else if (dz < body->model->min.z * 0.8f) {
            dz = body->model->min.z * 0.8f;
        }
        dx += body->pos.x;
        dz += body->pos.z;
        cell = (struct SceneObject *)body->prevSlot;
        key = racer->section;
        ObjFindNearestAt(dx, dz, &key, (struct SceneObject **)&body->prevSlot, unset, slot);
        if (cell != (struct SceneObject *)body->prevSlot) {
            body->slot = (s32)cell;
        }
    }
}
