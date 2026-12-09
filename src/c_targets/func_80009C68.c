/* kmc-flags: -g */
#include "offroad_sound.h"

typedef struct {
    float x, y, z;
} Vec3f;

typedef struct {
    float x, z;
} Vec2f;

typedef struct {
    u8 unk00[0x44];
    s32 surface;
    u8 unk48[0x68 - 0x48];
} Wheel; /* 0x68 bytes */

typedef struct {
    u32 flags;
    u32 type;
    s32 index;
    u8 unkC[0x34 - 0xC];
    s32 cell;
    u8 unk38[0x3C - 0x38];
    s32 lane;
    u8 unk40[0x70 - 0x40];
    float x;
    float y;
    float z;
    float vx;
    float vy;
    float vz;
    float pushX;
    u8 unk8C[0x90 - 0x8C];
    float pushZ;
    u8 unk94[0x98 - 0x94];
    float yaw;
    u8 unk9C[0xA4 - 0x9C];
    float yawRate;
    u8 unkA8[0xE8 - 0xA8];
    float unkE8;
    u8 unkEC[0xF0 - 0xEC];
    float speed;
    u8 unkF4[0xFC - 0xF4];
    float scrape;
    u8 unk100[0x108 - 0x100];
    s32 airTime;
    s32 corner;
    u8 unk110[0x124 - 0x110];
    Wheel wheel[4];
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

typedef struct {
    u8 unk0[0x18];
    float vx;
    float vy;
    float vz;
} Debris;

typedef struct {
    u8 unk0[0x18];
    s32 tag;
    u8 unk1C[0x30 - 0x1C];
    float x;
    float y;
    float z;
    u8 unk3C[0x58 - 0x3C];
    Debris *debris;
} Spark;

typedef struct {
    u8 unk0[0x3C];
    s32 unk3C;
    s32 yaw;
} Camera;

extern float (**gRacerMtxPtrs)[4];
extern float *gScratchMtx;
extern Bounds *gCollBounds;
extern Cell *gTrackSections;
extern Camera *gCollObj;
extern Vec3f D_80088130[4];
extern Vec2f D_80088098;
extern Vec2f D_800880A0;
extern Vec2f D_800880A8;
extern float D_800880E0;
extern float D_800880E4;
extern float D_80088118;
extern float gCollYawSin;
extern float gCollYawCos;
extern s32 gCollSection;
extern s32 D_801EC9C4;
extern s32 D_80086B0C[];
extern s32 TrackEdgeTest(Racer *, Vec2f **, Vec2f *, Vec2f *, Vec2f *);
extern s32 AngleAtan2Lerp(float, float);
extern float AngleSinCosLerp(s32, float *);
extern s32 MathAngleFromFloat(float *);
extern void MtxEuler(s32 *, float *);
extern void RacerStartRecovery(Racer *, s32);
extern Spark *ObjCloneFrom(s32 *, s32, Camera *);
extern s32 RacerPlayerIndex(Racer *);

/* Keep the racer off the track edge: project the four bounds corners
   (rotated by the car-type matrix) onto the edge normal of the racer's
   path segment; when a corner crosses the edge, push the car back, bleed
   speed along the edge, turn the car away and record the scrape. Returns
   0 when the car is clear of the edge, else 2. */
s32 RacerCollideEdge(Racer *r, Vec3f *pos)
{
    Vec2f *path;
    float (*m)[4];
    Spark *spark;
    Debris *debris;
    s32 lane;
    s32 ang;
    s32 i;
    s32 n;
    s32 best;
    s32 d;
    float min;
    float second;
    float f;
    float sign;

    r->corner = -1;
    r->flags &= ~0x40000;
    lane = r->lane;
    if (TrackEdgeTest(r, &path, &D_80088098, &D_800880A0, &D_800880A8) == 0) {
    clear:
        r->airTime++;
        return 0;
    }
    D_800880E4 = -(D_800880A8.x * r->vx + D_800880A8.z * r->vz);
    if (D_800880E4 < 0.0f) {
        goto clear;
    }
    ang = AngleAtan2Lerp(D_800880A0.x, D_800880A0.z);
    D_800880E0 = D_800880A0.x * gCollYawSin + D_800880A0.z * gCollYawCos;
    if (D_800880E0 < 0.0f) {
        ang -= 0x80000000;
    }
    m = gRacerMtxPtrs[r->index];
    D_80088130[0].x = gCollBounds->x0;
    D_80088130[0].z = gCollBounds->z1;
    D_80088130[1].x = gCollBounds->x1;
    D_80088130[1].z = gCollBounds->z1;
    D_80088130[2].x = gCollBounds->x0;
    D_80088130[2].z = gCollBounds->z0;
    D_80088130[3].x = gCollBounds->x1;
    D_80088130[3].z = gCollBounds->z0;
    n = 0;
    min = 0.0f;
    second = min;
    for (i = 0; i < 4; i++) {
        D_80088098.x = D_80088130[i].x * m[0][0] + D_80088130[i].z * m[0][2] + pos->x - path[lane].x;
        D_80088098.z = D_80088130[i].x * m[2][0] + D_80088130[i].z * m[2][2] + pos->z - path[lane].z;
        D_800880E0 = D_800880A8.x * D_80088098.x + D_800880A8.z * D_80088098.z;
        D_80088130[i].y = D_800880E0;
        if (D_800880E0 < 0.0f) {
            n++;
            if (D_800880E0 < min) {
                second = min;
                min = D_800880E0;
                best = i;
            } else if (D_800880E0 < second) {
                second = D_800880E0;
            }
        }
    }
    if (n == 0) {
        goto clear;
    }
    if (r->wheel[best].surface != 0 || (gTrackSections[r->cell].flags & 2)) {
        if (D_800880E4 > 46.933334f) {
            D_800880E4 = 46.933334f;
        }
        r->vx += D_800880E4 * D_800880A8.x;
        r->vz += D_800880E4 * D_800880A8.z;
    } else {
        f = D_800880E4 * 0.1f;
        r->vx += f * D_800880A8.x;
        r->vz += f * D_800880A8.z;
        if ((r->scrape += 0.2f) > 1.0f) {
            r->scrape = 1.0f;
        }
    }
    if (best < 2 || (r->wheel[best].surface == 0 && r->unkE8 > 0.0f)) {
        if ((D_800880E0 = r->pushX * AngleSinCosLerp(ang, &D_800880E4)) > 0.0f) {
            r->vx -= D_800880E0;
        }
        if ((D_800880E0 = r->pushZ * D_800880E4) > 0.0f) {
            r->vz -= D_800880E0;
        }
    } else if (r->unkE8 < 0.0f) {
        r->vx *= 0.7f;
        r->vz *= 0.7f;
    } else {
        D_800880E0 = r->speed * 0.02f * AngleSinCosLerp(ang, &D_800880E4);
        if (D_800880E0 * r->vx > 0.0f) {
            r->vx -= D_800880E0;
        }
        D_800880E0 = r->speed * 0.02f * D_800880E4;
        if (D_800880E0 * r->vz > 0.0f) {
            r->vz -= D_800880E0;
        }
    }
    if (n >= 2) {
        D_80088098.x = -second * D_800880A8.x;
        D_80088098.z = -second * D_800880A8.z;
        r->x += D_80088098.x;
        r->z += D_80088098.z;
        r->pushX += D_80088098.x;
        r->pushZ += D_80088098.z;
        min -= second;
    }
    if (best >= 0) {
        if (best < 2) {
            D_80088098.x = D_80088130[best + 2].x * m[0][0] + D_80088130[best + 2].z * m[0][2];
            D_80088098.z = D_80088130[best + 2].x * m[2][0] + D_80088130[best + 2].z * m[2][2];
            D_80088098.x = D_80088130[best].x * m[0][0] + D_80088130[best].z * m[0][2] - min * D_800880A8.x - D_80088098.x;
            D_80088098.z = D_80088130[best].x * m[2][0] + D_80088130[best].z * m[2][2] - min * D_800880A8.z - D_80088098.z;
        } else if (best < 4) {
            D_80088098.x = D_80088130[best - 2].x * m[0][0] + D_80088130[best - 2].z * m[0][2];
            D_80088098.z = D_80088130[best - 2].x * m[2][0] + D_80088130[best - 2].z * m[2][2];
            D_80088098.x = D_80088098.x - (D_80088130[best].x * m[0][0] + D_80088130[best].z * m[0][2] - min * D_800880A8.x);
            D_80088098.z = D_80088098.z - (D_80088130[best].x * m[2][0] + D_80088130[best].z * m[2][2] - min * D_800880A8.z);
        }
    }
    d = AngleAtan2Lerp(D_80088098.x, D_80088098.z);
    d -= MathAngleFromFloat(&r->yaw);
    if (d >= 0 ? d > 0x20000000 : -d > 0x20000000) {
        d >>= 2;
    }
    if (best < 2) {
        sign = 1.0f;
        if (best == 0) {
            sign = -1.0f;
        }
        if ((sign < 0.0f) != (r->yawRate < 0.0f)) {
            r->yawRate = 0.0f;
            r->yaw += d * 0.33f;
            gCollObj->yaw = MathAngleFromFloat(&r->yaw);
        }
        D_800880E0 = -(D_800880A8.x * gCollYawSin + D_800880A8.z * gCollYawCos);
        if (D_800880E0 > 0.7071f) {
            D_80088118 = r->vx * r->vx + r->vz * r->vz;
            if (D_80088118 < 550.68445f) {
                RacerStartRecovery(r, 0x3C);
            }
        }
    }
    MtxEuler(&gCollObj->unk3C, gScratchMtx);
    D_80088098.x = (D_80088130[best].x * m[0][0] + D_80088130[best].z * m[0][2]) - (D_80088130[best].x * gScratchMtx[0] + D_80088130[best].z * gScratchMtx[2]);
    D_80088098.z = (D_80088130[best].x * m[2][0] + D_80088130[best].z * m[2][2]) - (D_80088130[best].x * gScratchMtx[8] + D_80088130[best].z * gScratchMtx[10]);
    if ((D_800880E0 = min * -0.1f) > 8.0f) {
        D_800880E0 = 8.0f;
    }
    min += D_800880E0;
    D_80088098.x -= min * D_800880A8.x;
    D_80088098.z -= min * D_800880A8.z;
    r->x += D_80088098.x;
    r->z += D_80088098.z;
    r->pushX += D_80088098.x;
    r->pushZ += D_80088098.z;
    if (r->airTime < 10 && (d >= 0 ? d <= 0x038E38E4 : -d <= 0x038E38E4)) {
        r->flags |= 0x40000;
    }
    r->corner = best;
    if ((r->flags & 2) && r->speed > 5.866667f) {
        if (r->wheel[best].surface != 0) {
            D_800880E0 = r->vx * AngleSinCosLerp(ang, &D_800880E4);
            D_800880E4 = D_800880E4 * r->vz;
            D_800880E0 = D_800880E0 * D_800880E0 + D_800880E4 * D_800880E4;
            if (D_800880E0 > 3915.9783f) {
                spark = ObjCloneFrom(&D_801EC9C4, gCollSection, gCollObj);
                if (spark != 0) {
                    spark->tag = (gCollSection << 16) | 0x8000;
                    spark->x = D_80088130[best].x * m[0][0] + D_80088130[best].z * m[0][2] + pos->x - min * D_800880A8.x;
                    spark->y = D_80088130[best].x * m[1][0] + D_80088130[best].z * m[1][2] + pos->y;
                    spark->z = D_80088130[best].x * m[2][0] + D_80088130[best].z * m[2][2] + pos->z - min * D_800880A8.z;
                    debris = spark->debris;
                    if (debris != 0) {
                        debris->vx = r->vx * 0.9f;
                        debris->vy = r->vy * 0.9f;
                        debris->vz = r->vz * 0.9f;
                    }
                }
            }
            if (best < 2 && !(r->flags & 0x40000)) {
                SoundPlayForPlayer(D_80086B0C[r->wheel[best].surface], RacerPlayerIndex(r));
            }
        }
    }
    r->airTime = 0;
    return 2;
}
