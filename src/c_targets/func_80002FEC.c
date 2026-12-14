/* kmc-flags: -g */
#include "offroad_scene.h"

extern s32 gNumRacers;
extern Racer gRacers[];
extern float *gRacerMatrices; /* 3x4 matrices */
extern s32 MathAngleFromFloat(float *);
extern void RacerSyncBody(Racer *, RacerBody *);

/* For every racer: place its four wheels in the world through its
   orientation matrix (front pair relative to the body's front axle, rear
   pair to the rear axle), convert its three angles into the body, and
   call RacerSyncBody. */
void RacerUpdateWheels(void)
{
    s32 i;
    Racer *racer;
    RacerBody *body;
    float *mtx;
    float axleOfs;

    for (i = 0; i < gNumRacers; i++) {
        racer = &gRacers[i];
        body = racer->body;
        mtx = gRacerMatrices + racer->index * 12;
        axleOfs = mtx[2] * body->frontZ + racer->pos.x;
        racer->wheel[0].worldPos.x = mtx[0] * racer->wheel[0].localX + mtx[1] * (racer->wheel[0].localY - body->frontY) + axleOfs;
        racer->wheel[1].worldPos.x = mtx[0] * racer->wheel[1].localX + mtx[1] * (racer->wheel[1].localY - body->frontY) + axleOfs;
        axleOfs = mtx[6] * body->frontZ + racer->pos.y;
        racer->wheel[0].worldPos.y = mtx[4] * racer->wheel[0].localX + mtx[5] * (racer->wheel[0].localY - body->frontY) + axleOfs;
        racer->wheel[1].worldPos.y = mtx[4] * racer->wheel[1].localX + mtx[5] * (racer->wheel[1].localY - body->frontY) + axleOfs;
        axleOfs = mtx[10] * body->frontZ + racer->pos.z;
        racer->wheel[0].worldPos.z = mtx[8] * racer->wheel[0].localX + mtx[9] * (racer->wheel[0].localY - body->frontY) + axleOfs;
        racer->wheel[1].worldPos.z = mtx[8] * racer->wheel[1].localX + mtx[9] * (racer->wheel[1].localY - body->frontY) + axleOfs;
        axleOfs = mtx[2] * body->rearZ + racer->pos.x;
        racer->wheel[2].worldPos.x = mtx[0] * racer->wheel[2].localX + mtx[1] * (racer->wheel[2].localY - body->rearY) + axleOfs;
        racer->wheel[3].worldPos.x = mtx[0] * racer->wheel[3].localX + mtx[1] * (racer->wheel[3].localY - body->rearY) + axleOfs;
        axleOfs = mtx[6] * body->rearZ + racer->pos.y;
        racer->wheel[2].worldPos.y = mtx[4] * racer->wheel[2].localX + mtx[5] * (racer->wheel[2].localY - body->rearY) + axleOfs;
        racer->wheel[3].worldPos.y = mtx[4] * racer->wheel[3].localX + mtx[5] * (racer->wheel[3].localY - body->rearY) + axleOfs;
        axleOfs = mtx[10] * body->rearZ + racer->pos.z;
        racer->wheel[2].worldPos.z = mtx[8] * racer->wheel[2].localX + mtx[9] * (racer->wheel[2].localY - body->rearY) + axleOfs;
        racer->wheel[3].worldPos.z = mtx[8] * racer->wheel[3].localX + mtx[9] * (racer->wheel[3].localY - body->rearY) + axleOfs;
        body->angle[0] = MathAngleFromFloat(&racer->angle[0]);
        body->angle[1] = MathAngleFromFloat(&racer->angle[1]);
        body->angle[2] = MathAngleFromFloat(&racer->angle[2]);
        RacerSyncBody(racer, body);
    }
}
