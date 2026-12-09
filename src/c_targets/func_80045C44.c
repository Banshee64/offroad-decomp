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

extern Vec3f gPickupScratchVec;
extern Vec3f gPickupSpawnPos;
extern Vec3f *gPathEdgeB;
extern Vec3f *gPathEdgeA;
extern s32 gFinishLinePos;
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
    if (gCurPath->dist[i] > gFinishLinePos + 0x1900) {
        return 0;
    }
    flag = gTrackSections[cell].flags & 2;
    gPickupSpawnPos.x = gPathEdgeB[i].x - gPathEdgeA[i].x;
    gPickupSpawnPos.z = gPathEdgeB[i].z - gPathEdgeA[i].z;
    gPickupScratchVec.x = gPickupSpawnPos.x * 0.4f;
    gPickupScratchVec.z = gPickupSpawnPos.z * 0.4f;
    if (flag) {
        gPickupSpawnPos.x = gPickupSpawnPos.x * 0.1f;
        gPickupSpawnPos.z = gPickupSpawnPos.z * 0.1f;
    } else {
        gPickupSpawnPos.x = (gCurPath->pathA[i].x - gPathEdgeA[i].x) * 0.25f;
        gPickupSpawnPos.z = (gCurPath->pathA[i].z - gPathEdgeA[i].z) * 0.25f;
    }
    gPickupSpawnPos.x -= gPickupScratchVec.x;
    gPickupSpawnPos.z -= gPickupScratchVec.z;
    s = RandAbs();
    gPickupSpawnPos.x = s * gPickupSpawnPos.x + gPickupScratchVec.x + gPathEdgeA[i].x;
    gPickupSpawnPos.z = s * gPickupSpawnPos.z + gPickupScratchVec.z + gPathEdgeA[i].z;
    if (PickupSpawnRing(gPickupSpawnPos.x, gPickupSpawnPos.z, cell, arg0, 1) == 0) {
        return 0;
    }
    i += RandRange(1);
    gPickupSpawnPos.x = gPathEdgeB[i].x - gPathEdgeA[i].x;
    gPickupSpawnPos.z = gPathEdgeB[i].z - gPathEdgeA[i].z;
    gPickupScratchVec.x = gPickupSpawnPos.x * 0.4f;
    gPickupScratchVec.z = gPickupSpawnPos.z * 0.4f;
    if (flag) {
        gPickupSpawnPos.x = gPickupSpawnPos.x * 0.1f;
        gPickupSpawnPos.z = gPickupSpawnPos.z * 0.1f;
    } else {
        gPickupSpawnPos.x = (gCurPath->pathB[i].x - gPathEdgeB[i].x) * 0.25f;
        gPickupSpawnPos.z = (gCurPath->pathB[i].z - gPathEdgeB[i].z) * 0.25f;
    }
    gPickupSpawnPos.x += gPickupScratchVec.x;
    gPickupSpawnPos.z += gPickupScratchVec.z;
    s = RandAbs();
    gPickupScratchVec.x = s * gPickupSpawnPos.x + gPathEdgeB[i].x - gPickupScratchVec.x;
    gPickupScratchVec.z = s * gPickupSpawnPos.z + gPathEdgeB[i].z - gPickupScratchVec.z;
    return PickupSpawnRing(gPickupScratchVec.x, gPickupScratchVec.z, cell, arg0, 1);
}
