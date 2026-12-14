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

/* Marker task for the task's player: for each of the four markers, when
   its racer's body is no deeper than half the camera target's view depth
   and within 32000 progress of the player's racer, set flag 1 and place it
   in screen space by road position difference, fading with distance;
   otherwise set flag 4 and float it 64 above the racer's body. */
void MarkerUpdateTask(void)
{
    s32 player = gCurrentTask->player;
    s32 i;
    SceneObject *marker;
    Racer *racer;
    RacerBody *body;

    for (i = 0; i < 4; i++) {
        marker = gMarkers[i];
        if (marker == 0) {
            continue;
        }
        racer = gMarkerRacers[i];
        body = racer->body;
        if (!(body->viewDepth[player] > (gCameraTargets[player]->viewDepth[player] >> 1))
            && ABS(racer->progress - gRacers[gPlayerRacers[player]].progress) < 32000) {
            marker->flags = (marker->flags | 1) & ~4;
            marker->pos.z = ABS(gRacers[gPlayerRacers[player]].progress - racer->progress) * 3.12500015e-05f;
        } else {
            marker->flags = (marker->flags & ~1) | 4;
        }
        if (marker->flags & 4) {
            marker->pos.x = body->pos.x;
            marker->pos.y = body->pos.y + body->model->max.y + 64.0f;
            marker->pos.z = body->pos.z;
            marker->slot = (s32)body; /* a marker's slot word holds the body it floats over */
        } else {
            marker->pos.x = (racer->roadPos - gRacers[gPlayerRacers[player]].roadPos + 1.0f) * 256.0f;
            marker->pos.y = 384.0f;
            marker->pos.z = marker->pos.z * 0.85f + ABS(gRacers[gPlayerRacers[player]].progress - racer->progress) * 4.68750022e-06f;
            marker->slot = 0;
        }
    }
    TaskSetNext(gCurrentTask->callback, 1);
}
