/* kmc-flags: -g */
#include "offroad_collision.h"

extern float (*gRacerMatrices)[3][4];
extern SceneModel *gCollBounds;
extern TrackSection *gTrackSections;
typedef struct {
    RacerVec3 pos;
    RacerVec3 normal;
} Probe;

extern Probe gCollPoints;
extern float gCollTmp14;
extern float gPhysicsStep;
extern float CollSectionItemsHeight(float, float, s32 *, RacerVec3 *, s32 *);
extern s32 SoundPlayAtRacer(s32, Racer *, s32);
extern void RacerStartFlip(Racer *, s32, s32);

/* Keeps the body's left or right corners (by roll, else by r->roadPos) out of
   the ground: for the corner over each of two wheel cells flagged 2, the
   car-type matrix rotates the bounds corner (gCollBounds) to a world point;
   if CollSectionItemsHeight finds ground above it, the racer is pushed up, its
   vertical speed is bounced and damped and 0x40 is returned. */
s32 RacerCollideCeiling(Racer *r, RacerVec3 *pos)
{
    float (*m)[4];
    s32 side;
    s32 cell;
    s32 unk;
    float d;

    unk = 0;
    if (r->groundedWheels != 0) {
        return 0;
    }
    m = gRacerMatrices[r->index];
    if (r->angle[2] < -59652324.0f) {
        side = 0;
    } else if (r->angle[2] > 59652324.0f) {
        side = 1;
    } else if (r->roadPos >= 0.5f) {
        side = 0;
    } else {
        side = 1;
    }
    cell = r->wheel[side].cell;
    if (gTrackSections[cell].flags & 2) {
        if (side) {
            gCollPoints.pos.x = gCollBounds->min.x * m[0][0] + gCollBounds->max.y * m[0][1] + gCollBounds->max.z * m[0][2] + pos->x;
            gCollPoints.pos.y = gCollBounds->min.x * m[1][0] + gCollBounds->max.y * m[1][1] + gCollBounds->max.z * m[1][2] + pos->y;
            gCollPoints.pos.z = gCollBounds->min.x * m[2][0] + gCollBounds->max.y * m[2][1] + gCollBounds->max.z * m[2][2] + pos->z;
        } else {
            gCollPoints.pos.x = gCollBounds->max.x * m[0][0] + gCollBounds->max.y * m[0][1] + gCollBounds->max.z * m[0][2] + pos->x;
            gCollPoints.pos.y = gCollBounds->max.x * m[1][0] + gCollBounds->max.y * m[1][1] + gCollBounds->max.z * m[1][2] + pos->y;
            gCollPoints.pos.z = gCollBounds->max.x * m[2][0] + gCollBounds->max.y * m[2][1] + gCollBounds->max.z * m[2][2] + pos->z;
        }
        d = CollSectionItemsHeight(gCollPoints.pos.x, gCollPoints.pos.z, &cell, &gCollPoints.normal, &unk);
        if (d != 1.1754942e-38f) {
            d -= gCollPoints.pos.y;
            if (d < 0.0f) {
                SoundPlayAtRacer(0x2EE, r, 0xFF);
                r->pos.y += gPhysicsStep * r->vel.y + d;
                pos->y += d;
                if (r->vel.y > 0.0f) {
                    r->vel.y *= -0.25f;
                }
                gCollTmp14 = 0.6f;
                if (r->helmetValue != 0) {
                    gCollTmp14 = 0.70000005f;
                }
                r->vel.y -= 33.0f;
                r->vel.x *= gCollTmp14;
                r->vel.z *= gCollTmp14;
                if (r->flags & 0x20) {
                    RacerStartFlip(r, 1, 0);
                } else if (r->angVel.x > -0.05235988f) {
                    r->angVel.x = -0.05235988f;
                }
                return 0x40;
            }
        }
    }
    cell = r->wheel[side + 2].cell;
    if (gTrackSections[cell].flags & 2) {
        if (side) {
            gCollPoints.pos.x = gCollBounds->min.x * m[0][0] + gCollBounds->max.y * m[0][1] + gCollBounds->min.z * m[0][2] + pos->x;
            gCollPoints.pos.y = gCollBounds->min.x * m[1][0] + gCollBounds->max.y * m[1][1] + gCollBounds->min.z * m[1][2] + pos->y;
            gCollPoints.pos.z = gCollBounds->min.x * m[2][0] + gCollBounds->max.y * m[2][1] + gCollBounds->min.z * m[2][2] + pos->z;
        } else {
            gCollPoints.pos.x = gCollBounds->max.x * m[0][0] + gCollBounds->max.y * m[0][1] + gCollBounds->min.z * m[0][2] + pos->x;
            gCollPoints.pos.y = gCollBounds->max.x * m[1][0] + gCollBounds->max.y * m[1][1] + gCollBounds->min.z * m[1][2] + pos->y;
            gCollPoints.pos.z = gCollBounds->max.x * m[2][0] + gCollBounds->max.y * m[2][1] + gCollBounds->min.z * m[2][2] + pos->z;
        }
        d = CollSectionItemsHeight(gCollPoints.pos.x, gCollPoints.pos.z, &cell, &gCollPoints.normal, &unk);
        if (d != 1.1754942e-38f) {
            d -= gCollPoints.pos.y;
            if (d < 0.0f) {
                SoundPlayAtRacer(0x2EE, r, 0xFF);
                r->pos.y += gPhysicsStep * r->vel.y + d;
                pos->y += d;
                if (r->vel.y > 0.0f) {
                    r->vel.y *= -0.25f;
                }
                gCollTmp14 = 0.6f;
                if (r->helmetValue != 0) {
                    gCollTmp14 = 0.70000005f;
                }
                r->vel.y -= 33.0f;
                r->vel.x *= gCollTmp14;
                r->vel.z *= gCollTmp14;
                if (r->flags & 0x20) {
                    RacerStartFlip(r, 1, 0);
                } else if (r->angVel.x > -0.05235988f) {
                    r->angVel.x = -0.05235988f;
                }
                return 0x40;
            }
        }
    }
    return 0;
}
