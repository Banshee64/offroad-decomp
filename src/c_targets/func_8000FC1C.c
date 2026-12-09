/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    float x, y, z;
} Vec3f;

typedef struct {
    u8 unk00[0x50];
    s32 cell;
    u8 unk54[0x64 - 0x54];
    s32 unk64;
} Wheel; /* 0x68 bytes */

typedef struct {
    u32 flags;
    u32 type;
    s32 index;
    u8 unkC[0x5C - 0xC];
    float unk5C;
    u8 unk60[0x74 - 0x60];
    float y;
    u8 unk78[0x7C - 0x78];
    float vx;
    float vy;
    float vz;
    u8 unk88[0x9C - 0x88];
    float pitch;
    float unkA0;
    u8 unkA4[0xC8 - 0xA4];
    s32 unkC8;
    u8 unkCC[0x124 - 0xCC];
    Wheel wheel[4];
    s32 unk2C4;
} Racer;

typedef struct {
    float unk00;
    float x1;
    float unk08;
    float z0;
    float x0;
    float y;
    float z1;
} Bounds;

typedef struct {
    u32 flags;
    u8 unk4[0xC];
} Cell;

extern float (*gRacerMatrices)[3][4];
extern Bounds *gCollBounds;
extern Cell *gTrackSections;
typedef struct {
    Vec3f pos;
    Vec3f normal;
} Probe;

extern Probe gCollPoints;
extern float gCollTmp14;
extern float gPhysicsStep;
extern float CollSectionItemsHeight(float, float, s32 *, Vec3f *, s32 *);
extern s32 SoundPlayAtRacer(s32, Racer *, s32);
extern void RacerStartFlip(Racer *, s32, s32);

/* Keeps the body's front or rear corners (by pitch, else by r->unk5C) out of
   the ground: for the corner over each of two wheel cells flagged 2, the
   car-type matrix rotates the bounds corner (gCollBounds) to a world point;
   if CollSectionItemsHeight finds ground above it, the racer is pushed up, its
   vertical speed is bounced and damped and 0x40 is returned. */
s32 RacerCollideCeiling(Racer *r, Vec3f *pos)
{
    float (*m)[4];
    s32 side;
    s32 cell;
    s32 unk;
    float d;

    unk = 0;
    if (r->unkC8 != 0) {
        return 0;
    }
    m = gRacerMatrices[r->index];
    if (r->pitch < -59652324.0f) {
        side = 0;
    } else if (r->pitch > 59652324.0f) {
        side = 1;
    } else if (r->unk5C >= 0.5f) {
        side = 0;
    } else {
        side = 1;
    }
    cell = r->wheel[side].cell;
    if (gTrackSections[cell].flags & 2) {
        if (side) {
            gCollPoints.pos.x = gCollBounds->x1 * m[0][0] + gCollBounds->y * m[0][1] + gCollBounds->z1 * m[0][2] + pos->x;
            gCollPoints.pos.y = gCollBounds->x1 * m[1][0] + gCollBounds->y * m[1][1] + gCollBounds->z1 * m[1][2] + pos->y;
            gCollPoints.pos.z = gCollBounds->x1 * m[2][0] + gCollBounds->y * m[2][1] + gCollBounds->z1 * m[2][2] + pos->z;
        } else {
            gCollPoints.pos.x = gCollBounds->x0 * m[0][0] + gCollBounds->y * m[0][1] + gCollBounds->z1 * m[0][2] + pos->x;
            gCollPoints.pos.y = gCollBounds->x0 * m[1][0] + gCollBounds->y * m[1][1] + gCollBounds->z1 * m[1][2] + pos->y;
            gCollPoints.pos.z = gCollBounds->x0 * m[2][0] + gCollBounds->y * m[2][1] + gCollBounds->z1 * m[2][2] + pos->z;
        }
        d = CollSectionItemsHeight(gCollPoints.pos.x, gCollPoints.pos.z, &cell, &gCollPoints.normal, &unk);
        if (d != 1.1754942e-38f) {
            d -= gCollPoints.pos.y;
            if (d < 0.0f) {
                SoundPlayAtRacer(0x2EE, r, 0xFF);
                r->y += gPhysicsStep * r->vy + d;
                pos->y += d;
                if (r->vy > 0.0f) {
                    r->vy *= -0.25f;
                }
                gCollTmp14 = 0.6f;
                if (r->wheel[3].unk64 != 0) {
                    gCollTmp14 = 0.70000005f;
                }
                r->vy -= 33.0f;
                r->vx *= gCollTmp14;
                r->vz *= gCollTmp14;
                if (r->flags & 0x20) {
                    RacerStartFlip(r, 1, 0);
                } else if (r->unkA0 > -0.05235988f) {
                    r->unkA0 = -0.05235988f;
                }
                return 0x40;
            }
        }
    }
    cell = r->wheel[side + 2].cell;
    if (gTrackSections[cell].flags & 2) {
        if (side) {
            gCollPoints.pos.x = gCollBounds->x1 * m[0][0] + gCollBounds->y * m[0][1] + gCollBounds->z0 * m[0][2] + pos->x;
            gCollPoints.pos.y = gCollBounds->x1 * m[1][0] + gCollBounds->y * m[1][1] + gCollBounds->z0 * m[1][2] + pos->y;
            gCollPoints.pos.z = gCollBounds->x1 * m[2][0] + gCollBounds->y * m[2][1] + gCollBounds->z0 * m[2][2] + pos->z;
        } else {
            gCollPoints.pos.x = gCollBounds->x0 * m[0][0] + gCollBounds->y * m[0][1] + gCollBounds->z0 * m[0][2] + pos->x;
            gCollPoints.pos.y = gCollBounds->x0 * m[1][0] + gCollBounds->y * m[1][1] + gCollBounds->z0 * m[1][2] + pos->y;
            gCollPoints.pos.z = gCollBounds->x0 * m[2][0] + gCollBounds->y * m[2][1] + gCollBounds->z0 * m[2][2] + pos->z;
        }
        d = CollSectionItemsHeight(gCollPoints.pos.x, gCollPoints.pos.z, &cell, &gCollPoints.normal, &unk);
        if (d != 1.1754942e-38f) {
            d -= gCollPoints.pos.y;
            if (d < 0.0f) {
                SoundPlayAtRacer(0x2EE, r, 0xFF);
                r->y += gPhysicsStep * r->vy + d;
                pos->y += d;
                if (r->vy > 0.0f) {
                    r->vy *= -0.25f;
                }
                gCollTmp14 = 0.6f;
                if (r->wheel[3].unk64 != 0) {
                    gCollTmp14 = 0.70000005f;
                }
                r->vy -= 33.0f;
                r->vx *= gCollTmp14;
                r->vz *= gCollTmp14;
                if (r->flags & 0x20) {
                    RacerStartFlip(r, 1, 0);
                } else if (r->unkA0 > -0.05235988f) {
                    r->unkA0 = -0.05235988f;
                }
                return 0x40;
            }
        }
    }
    return 0;
}
