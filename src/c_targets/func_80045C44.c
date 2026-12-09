/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    float x, y, z;
} Vec3f;

typedef struct {
    float x, z;
} Vec2f;

typedef struct {
    u8 unk0[0x34];
    s32 unk34;
    u8 unk38[0x40 - 0x38];
    s32 index;
} Racer;

typedef struct {
    u8 unk0[0x34];
    Vec2f *pathA;
    Vec2f *pathB;
    s32 *dist;
} Course;

typedef struct {
    u32 flags;
    u8 unk4[0xC];
} Cell; /* 16 bytes */

extern Vec3f D_80088340;
extern Vec3f D_8008834C;
extern Vec3f *gPathEdgeB;
extern Vec3f *gPathEdgeA;
extern s32 D_80102284;
extern Course *gCurPath;
extern Cell *gTrackSections;
extern Racer *gRacersByPlace;
extern void PathSelectCurrent(Racer *);
extern s32 PickupSpawnRing(float, float, s32, s32, s32);
extern float RandAbs(void);
extern s32 RandRange(s32);
extern s32 TrackSectionAt(float, float, s32);

/* Pick a spot ahead of the lead racer: walk 40 path points ahead in steps of
   10 (tracking the grid cell via TrackSectionAt), then try a randomised point
   near the right edge and, if PickupSpawnRing accepts it, one near the left
   edge a random distance further on. Returns 0 when too far ahead or when the
   first placement fails. */
s32 PickupSpawnAhead(s32 arg0)
{
    Racer *r;
    s32 i;
    s32 cell;
    s32 end;
    s32 flag;
    float s;

    r = gRacersByPlace;
    PathSelectCurrent(r);
    i = r->index;
    cell = r->unk34;
    end = i + 40;
    do {
        i += 10;
        cell = TrackSectionAt((gPathEdgeA[i].x + gPathEdgeB[i].x) * 0.5f, (gPathEdgeA[i].z + gPathEdgeB[i].z) * 0.5f, cell);
    } while (i < end);
    if (gCurPath->dist[i] > D_80102284 + 0x1900) {
        return 0;
    }
    flag = gTrackSections[cell].flags & 2;
    D_8008834C.x = gPathEdgeB[i].x - gPathEdgeA[i].x;
    D_8008834C.z = gPathEdgeB[i].z - gPathEdgeA[i].z;
    D_80088340.x = D_8008834C.x * 0.4f;
    D_80088340.z = D_8008834C.z * 0.4f;
    if (flag) {
        D_8008834C.x = D_8008834C.x * 0.1f;
        D_8008834C.z = D_8008834C.z * 0.1f;
    } else {
        D_8008834C.x = (gCurPath->pathA[i].x - gPathEdgeA[i].x) * 0.25f;
        D_8008834C.z = (gCurPath->pathA[i].z - gPathEdgeA[i].z) * 0.25f;
    }
    D_8008834C.x -= D_80088340.x;
    D_8008834C.z -= D_80088340.z;
    s = RandAbs();
    D_8008834C.x = s * D_8008834C.x + D_80088340.x + gPathEdgeA[i].x;
    D_8008834C.z = s * D_8008834C.z + D_80088340.z + gPathEdgeA[i].z;
    if (PickupSpawnRing(D_8008834C.x, D_8008834C.z, cell, arg0, 1) == 0) {
        return 0;
    }
    i += RandRange(1);
    D_8008834C.x = gPathEdgeB[i].x - gPathEdgeA[i].x;
    D_8008834C.z = gPathEdgeB[i].z - gPathEdgeA[i].z;
    D_80088340.x = D_8008834C.x * 0.4f;
    D_80088340.z = D_8008834C.z * 0.4f;
    if (flag) {
        D_8008834C.x = D_8008834C.x * 0.1f;
        D_8008834C.z = D_8008834C.z * 0.1f;
    } else {
        D_8008834C.x = (gCurPath->pathB[i].x - gPathEdgeB[i].x) * 0.25f;
        D_8008834C.z = (gCurPath->pathB[i].z - gPathEdgeB[i].z) * 0.25f;
    }
    D_8008834C.x += D_80088340.x;
    D_8008834C.z += D_80088340.z;
    s = RandAbs();
    D_80088340.x = s * D_8008834C.x + gPathEdgeB[i].x - D_80088340.x;
    D_80088340.z = s * D_8008834C.z + gPathEdgeB[i].z - D_80088340.z;
    return PickupSpawnRing(D_80088340.x, D_80088340.z, cell, arg0, 1);
}
