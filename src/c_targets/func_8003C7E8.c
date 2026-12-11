/* kmc-flags: -g */
#include "offroad_object.h"

#define ABS(x) ((x) < 0 ? -(x) : (x))

extern PlayerTask *gCurrentTask; /* current scheduler context */
extern SceneObject *gMarkers[];
extern Racer *gMarkerRacers[];
extern RacerBody *gCameraTargets[];
extern s32 gPlayerRacers[];
extern Racer gRacers[];
extern void TaskSetNext(u32 callback, s32 delay);

/* HUD task for the task's player: for each of the four markers, show
   it above its racer's object (flag 4) when that racer is within 32000 of
   the player's leader and not lapped, else place it on the progress strip
   by lateral offset, fading with distance (flag 1). */
void MarkerUpdateTask(void)
{
    s32 p = gCurrentTask->player;
    s32 i;
    SceneObject *m;
    Racer *r;
    RacerBody *o;

    for (i = 0; i < 4; i++) {
        m = gMarkers[i];
        if (m == 0) {
            continue;
        }
        r = gMarkerRacers[i];
        o = r->body;
        if (!(o->viewDepth[p] > (gCameraTargets[p]->viewDepth[p] >> 1))
            && ABS(r->progress - gRacers[gPlayerRacers[p]].progress) < 32000) {
            m->flags = (m->flags | 1) & ~4;
            m->pos.z = ABS(gRacers[gPlayerRacers[p]].progress - r->progress) * 3.12500015e-05f;
        } else {
            m->flags = (m->flags & ~1) | 4;
        }
        if (m->flags & 4) {
            m->pos.x = o->pos.x;
            m->pos.y = o->pos.y + o->model->max.y + 64.0f;
            m->pos.z = o->pos.z;
            m->slot = (s32)o; /* a marker's slot word holds the body it floats over */
        } else {
            m->pos.x = (r->roadPos - gRacers[gPlayerRacers[p]].roadPos + 1.0f) * 256.0f;
            m->pos.y = 384.0f;
            m->pos.z = m->pos.z * 0.85f + ABS(gRacers[gPlayerRacers[p]].progress - r->progress) * 4.68750022e-06f;
            m->slot = 0;
        }
    }
    TaskSetNext(gCurrentTask->callback, 1);
}
