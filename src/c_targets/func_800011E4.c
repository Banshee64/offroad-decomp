/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    float x, y, z;
} Vec3f;

typedef struct {
    s32 unk0;
    s32 count;
    Vec3f *left;
    Vec3f *right;
} Path;

typedef struct {
    u8 unk0[0x60];
    float *dims;
    u8 unk64[0x7C - 0x64];
    float height;
} Model;

typedef struct {
    u32 flags;
    u8 unk4[0x8 - 0x4];
    s32 slot;
    u8 unkC[0x10 - 0xC];
    Model *model;
    u8 unk14[0x34 - 0x14];
    s32 cell;
    u8 unk38[0x48 - 0x38];
    u32 state;
    u8 unk4C[0x58 - 0x4C];
    float lane;
    float roadPos;
    u8 unk60[0x64 - 0x60];
    s32 place;
    u8 unk68[0x70 - 0x68];
    float x;
    float y;
    float z;
    u8 unk7C[0x2D8 - 0x7C];
    float unk2D8;
    u8 unk2DC[0x2E4 - 0x2DC];
    float unk2E4;
    u8 unk2E8[0x2F4 - 0x2E8];
} Racer;

typedef struct {
    u8 unk0[0x3C];
    s32 *splits;
    s32 base;
} Course;

extern s32 gNumPaths;
extern Path **gPaths;
extern s32 gPathDirection;
extern s32 gNumRacers;
extern s32 gTrackStartSection;
extern Racer gRacers[];
extern u8 *gRacerMatrices;
extern u8 *gRacerInvMtx;
extern u8 **gRacerMtxPtrs;
extern u8 **gRacerInvMtxPtrs;
extern Racer *gRacersByPlace[];
extern s16 gAiDifficulty;
extern s16 gAiPacing;
extern float D_8006BFF0[][4];
extern float D_8006C06C[][2];
extern s32 gGameMode;
extern Course *gCurPath;
extern s32 gStartLineDist;
extern s32 gNextCheckpoint;
extern s32 gCheckpointBonusIdx;

extern s32 AngleAtan2(float, float);
extern float AngleSinCos(s32, float *);
extern float FloatRecipSafe(float);
extern float CollGroundHeight(float, float, s32 *, s32 *, s32 *, s32 *);
extern void PathSnapNearest(Racer *);
extern float PathRoadFraction(Racer *);
extern void MtxEulerTransAndInv(void *, float *, void *, void *);
extern void PathSelectCurrent(Racer *);
extern void RacerCountLap(Racer *);

/* Place the racers on the starting grid. Finds the track point nearest
 * pos, then lays the grid out backwards from it, two abreast, 2560 units
 * per row, dropping each car onto the ground. Note: when no ground is found
 * the fallback height interpolates with f after f was reused for the row
 * distance; retail does the same. The second pass assigns starting places
 * and the rank table. */
void RacerPlaceOnGrid(s32 *pos)
{
    s32 hit[4];
    float dirZ;
    s32 found;
    s32 kind;
    float f = 1e11f;
    Path *path;
    s32 i;
    s32 j;
    s32 n;
    s32 near;
    s32 k;
    float dx;
    float dz;
    float d;
    float dirX;
    s32 slot;
    s32 row;
    s32 cell;
    Racer *r;

    path = 0;
    n = gNumPaths;
    for (slot = 0; slot < n; slot++) {
        Path *p = gPaths[slot];
        for (j = 1; j < p->count - 2; j++) {
            dx = pos[0] - p->left[j].x;
            dz = pos[1] - p->left[j].z;
            d = dx * dx + dz * dz;
            if (d < f) {
                near = j;
                f = d;
                path = p;
            }
        }
    }
    if (gPathDirection == 1) {
        k = near - 1;
    } else {
        k = near + 1;
    }
    dirX = AngleSinCos(AngleAtan2(path->left[near].x - path->left[k].x,
                                       path->left[near].z - path->left[k].z), &dirZ);
    cell = gTrackStartSection;
    for (i = gNumRacers - 1; i >= 0; i--) {
        r = &gRacers[i];
        slot = gNumRacers - 1 - i;
        dx = FloatRecipSafe(2.0f);
        row = slot / 2;
        f = (slot - row * 2) * dx;
        f += dx / 2.0f;
        r->lane = f;
        r->x = path->right[near].x * f + path->left[near].x * (1.0f - f);
        r->z = path->right[near].z * f + path->left[near].z * (1.0f - f);
        f = row * 5 * 512;
        kind = -1;
        found = 0;
        r->cell = cell;
        dx = f * dirX;
        dz = f * dirZ;
        r->x -= dx;
        r->z -= dz;
        r->y = CollGroundHeight(r->x, r->z, &r->cell, hit, &found, &kind);
        if (r->y == 1.1754942e-38f) {
            r->y = path->right[near].y * f + path->left[near].y * (1.0f - f);
        }
        r->y -= r->model->dims[1] * 1.25f;
        r->y += r->model->height;
        PathSnapNearest(r);
        r->roadPos = PathRoadFraction(r);
        MtxEulerTransAndInv((u8 *)r->model + 0x3C, &r->x, gRacerMatrices + r->slot * 0x30, gRacerInvMtx + r->slot * 0x30);
        gRacerMtxPtrs[r->slot] = gRacerMatrices + r->slot * 0x30;
        gRacerInvMtxPtrs[r->slot] = gRacerInvMtx + r->slot * 0x30;
        cell = r->cell;
    }
    for (i = 0; i < gNumRacers; i++) {
        r = &gRacers[i];
        r->place = gNumRacers - 1 - i;
        r->state = r->state | (r->place << 24) | 0xFF0000;
        gRacersByPlace[r->place] = r;
        PathSelectCurrent(r);
        if (gAiPacing != 0 && !(r->flags & 1)) {
            r->unk2E4 = D_8006BFF0[r->place][0] + D_8006C06C[gAiDifficulty][0];
            r->unk2D8 = D_8006BFF0[r->place][1] + D_8006C06C[gAiDifficulty][0];
            if (gAiDifficulty >= 3 && r->place == 0) {
                r->unk2E4 += -0.02f;
                r->unk2D8 += -0.02f;
            }
            if (gGameMode == 1) {
                if (r->place == 7) {
                    r->state &= 0xFF00FFFF;
                }
                r->unk2E4 = D_8006BFF0[0][0] + D_8006C06C[gAiDifficulty][0];
                r->unk2D8 = D_8006BFF0[0][1] + D_8006C06C[gAiDifficulty][0];
            }
        }
        if (gCurPath->splits[near] + gCurPath->base >= gStartLineDist) {
            RacerCountLap(r);
        }
    }
    gNextCheckpoint = 0;
    gCheckpointBonusIdx = 0;
}
