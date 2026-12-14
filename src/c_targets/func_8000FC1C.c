/* kmc-flags: -g */
#include "offroad_collision.h"

extern float (*gRacerMatrices)[3][4];
extern SceneModel *gCollBounds;
extern TrackSection *gTrackSections;
extern RacerVec3 gCollPoints[4]; /* [0] probe point, [1] ground normal out */
extern float gCollTmp14;
extern float gPhysicsStep;
extern float CollSectionItemsHeight(float, float, s32 *, RacerVec3 *, s32 *);
extern s32 SoundPlayAtRacer(s32, Racer *, s32);
extern void RacerStartFlip(Racer *, s32, s32);

/* Keeps the body's left or right corners (by roll, else by racer->roadPos) out of
   the ground: for the corner over each of two wheel cells flagged 2, the
   car-type matrix rotates the bounds corner (gCollBounds) to a world point;
   if CollSectionItemsHeight finds ground above it, the racer is pushed up, its
   vertical speed is bounced and damped and 0x40 is returned. */
s32 RacerCollideCeiling(Racer *racer, RacerVec3 *pos)
{
    float (*mtx)[4];
    s32 side;
    s32 cell;
    s32 unk;
    float height;

    unk = 0;
    if (racer->groundedWheels != 0) {
        return 0;
    }
    mtx = gRacerMatrices[racer->index];
    if (racer->angle[2] < -59652324.0f) {
        side = 0;
    } else if (racer->angle[2] > 59652324.0f) {
        side = 1;
    } else if (racer->roadPos >= 0.5f) {
        side = 0;
    } else {
        side = 1;
    }
    cell = racer->wheel[side].cell;
    if (gTrackSections[cell].flags & 2) {
        if (side) {
            gCollPoints[0].x = gCollBounds->min.x * mtx[0][0] + gCollBounds->max.y * mtx[0][1] + gCollBounds->max.z * mtx[0][2] + pos->x;
            gCollPoints[0].y = gCollBounds->min.x * mtx[1][0] + gCollBounds->max.y * mtx[1][1] + gCollBounds->max.z * mtx[1][2] + pos->y;
            gCollPoints[0].z = gCollBounds->min.x * mtx[2][0] + gCollBounds->max.y * mtx[2][1] + gCollBounds->max.z * mtx[2][2] + pos->z;
        } else {
            gCollPoints[0].x = gCollBounds->max.x * mtx[0][0] + gCollBounds->max.y * mtx[0][1] + gCollBounds->max.z * mtx[0][2] + pos->x;
            gCollPoints[0].y = gCollBounds->max.x * mtx[1][0] + gCollBounds->max.y * mtx[1][1] + gCollBounds->max.z * mtx[1][2] + pos->y;
            gCollPoints[0].z = gCollBounds->max.x * mtx[2][0] + gCollBounds->max.y * mtx[2][1] + gCollBounds->max.z * mtx[2][2] + pos->z;
        }
        height = CollSectionItemsHeight(gCollPoints[0].x, gCollPoints[0].z, &cell, &gCollPoints[1], &unk);
        if (height != 1.1754942e-38f) {
            height -= gCollPoints[0].y;
            if (height < 0.0f) {
                SoundPlayAtRacer(0x2EE, racer, 0xFF);
                racer->pos.y += gPhysicsStep * racer->vel.y + height;
                pos->y += height;
                if (racer->vel.y > 0.0f) {
                    racer->vel.y *= -0.25f;
                }
                gCollTmp14 = 0.6f;
                if (racer->helmetValue != 0) {
                    gCollTmp14 = 0.70000005f;
                }
                racer->vel.y -= 33.0f;
                racer->vel.x *= gCollTmp14;
                racer->vel.z *= gCollTmp14;
                if (racer->flags & 0x20) {
                    RacerStartFlip(racer, 1, 0);
                } else if (racer->angVel.x > -0.05235988f) {
                    racer->angVel.x = -0.05235988f;
                }
                return 0x40;
            }
        }
    }
    cell = racer->wheel[side + 2].cell;
    if (gTrackSections[cell].flags & 2) {
        if (side) {
            gCollPoints[0].x = gCollBounds->min.x * mtx[0][0] + gCollBounds->max.y * mtx[0][1] + gCollBounds->min.z * mtx[0][2] + pos->x;
            gCollPoints[0].y = gCollBounds->min.x * mtx[1][0] + gCollBounds->max.y * mtx[1][1] + gCollBounds->min.z * mtx[1][2] + pos->y;
            gCollPoints[0].z = gCollBounds->min.x * mtx[2][0] + gCollBounds->max.y * mtx[2][1] + gCollBounds->min.z * mtx[2][2] + pos->z;
        } else {
            gCollPoints[0].x = gCollBounds->max.x * mtx[0][0] + gCollBounds->max.y * mtx[0][1] + gCollBounds->min.z * mtx[0][2] + pos->x;
            gCollPoints[0].y = gCollBounds->max.x * mtx[1][0] + gCollBounds->max.y * mtx[1][1] + gCollBounds->min.z * mtx[1][2] + pos->y;
            gCollPoints[0].z = gCollBounds->max.x * mtx[2][0] + gCollBounds->max.y * mtx[2][1] + gCollBounds->min.z * mtx[2][2] + pos->z;
        }
        height = CollSectionItemsHeight(gCollPoints[0].x, gCollPoints[0].z, &cell, &gCollPoints[1], &unk);
        if (height != 1.1754942e-38f) {
            height -= gCollPoints[0].y;
            if (height < 0.0f) {
                SoundPlayAtRacer(0x2EE, racer, 0xFF);
                racer->pos.y += gPhysicsStep * racer->vel.y + height;
                pos->y += height;
                if (racer->vel.y > 0.0f) {
                    racer->vel.y *= -0.25f;
                }
                gCollTmp14 = 0.6f;
                if (racer->helmetValue != 0) {
                    gCollTmp14 = 0.70000005f;
                }
                racer->vel.y -= 33.0f;
                racer->vel.x *= gCollTmp14;
                racer->vel.z *= gCollTmp14;
                if (racer->flags & 0x20) {
                    RacerStartFlip(racer, 1, 0);
                } else if (racer->angVel.x > -0.05235988f) {
                    racer->angVel.x = -0.05235988f;
                }
                return 0x40;
            }
        }
    }
    return 0;
}
