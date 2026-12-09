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
    Racer *r;
    RacerBody *b;
    float *m;
    float t;

    for (i = 0; i < gNumRacers; i++) {
        r = &gRacers[i];
        b = r->body;
        m = gRacerMatrices + r->index * 12;
        t = m[2] * b->frontZ + r->pos.x;
        r->wheel[0].worldPos.x = m[0] * r->wheel[0].localX + m[1] * (r->wheel[0].localY - b->frontY) + t;
        r->wheel[1].worldPos.x = m[0] * r->wheel[1].localX + m[1] * (r->wheel[1].localY - b->frontY) + t;
        t = m[6] * b->frontZ + r->pos.y;
        r->wheel[0].worldPos.y = m[4] * r->wheel[0].localX + m[5] * (r->wheel[0].localY - b->frontY) + t;
        r->wheel[1].worldPos.y = m[4] * r->wheel[1].localX + m[5] * (r->wheel[1].localY - b->frontY) + t;
        t = m[10] * b->frontZ + r->pos.z;
        r->wheel[0].worldPos.z = m[8] * r->wheel[0].localX + m[9] * (r->wheel[0].localY - b->frontY) + t;
        r->wheel[1].worldPos.z = m[8] * r->wheel[1].localX + m[9] * (r->wheel[1].localY - b->frontY) + t;
        t = m[2] * b->rearZ + r->pos.x;
        r->wheel[2].worldPos.x = m[0] * r->wheel[2].localX + m[1] * (r->wheel[2].localY - b->rearY) + t;
        r->wheel[3].worldPos.x = m[0] * r->wheel[3].localX + m[1] * (r->wheel[3].localY - b->rearY) + t;
        t = m[6] * b->rearZ + r->pos.y;
        r->wheel[2].worldPos.y = m[4] * r->wheel[2].localX + m[5] * (r->wheel[2].localY - b->rearY) + t;
        r->wheel[3].worldPos.y = m[4] * r->wheel[3].localX + m[5] * (r->wheel[3].localY - b->rearY) + t;
        t = m[10] * b->rearZ + r->pos.z;
        r->wheel[2].worldPos.z = m[8] * r->wheel[2].localX + m[9] * (r->wheel[2].localY - b->rearY) + t;
        r->wheel[3].worldPos.z = m[8] * r->wheel[3].localX + m[9] * (r->wheel[3].localY - b->rearY) + t;
        b->angle[0] = MathAngleFromFloat(&r->angle[0]);
        b->angle[1] = MathAngleFromFloat(&r->angle[1]);
        b->angle[2] = MathAngleFromFloat(&r->angle[2]);
        RacerSyncBody(r, b);
    }
}
