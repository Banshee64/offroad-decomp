/* kmc-flags: -g */
#include "offroad_track.h"

extern s32 gNumPaths;
extern TrackPath **gPaths;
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
extern TrackAiPaceRow gAiPaceTable[];
extern TrackAiPace gAiDifficultyPace[];
extern s32 gGameMode;
extern TrackPath *gCurPath;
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
    TrackPath *path;
    s32 i;
    s32 j;
    s32 n;
    s32 near;
    s32 k;
    float dx;
    float dz;
    float distSq;
    float dirX;
    s32 slot;
    s32 row;
    s32 cell;
    Racer *racer;

    path = 0;
    n = gNumPaths;
    for (slot = 0; slot < n; slot++) {
        TrackPath *candidate = gPaths[slot];
        for (j = 1; j < candidate->count - 2; j++) {
            dx = pos[0] - candidate->left[j].x;
            dz = pos[1] - candidate->left[j].z;
            distSq = dx * dx + dz * dz;
            if (distSq < f) {
                near = j;
                f = distSq;
                path = candidate;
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
        racer = &gRacers[i];
        slot = gNumRacers - 1 - i;
        dx = FloatRecipSafe(2.0f);
        row = slot / 2;
        f = (slot - row * 2) * dx;
        f += dx / 2.0f;
        racer->laneTarget = f;
        racer->pos.x = path->right[near].x * f + path->left[near].x * (1.0f - f);
        racer->pos.z = path->right[near].z * f + path->left[near].z * (1.0f - f);
        f = row * 5 * 512;
        kind = -1;
        found = 0;
        racer->section = cell;
        dx = f * dirX;
        dz = f * dirZ;
        racer->pos.x -= dx;
        racer->pos.z -= dz;
        racer->pos.y = CollGroundHeight(racer->pos.x, racer->pos.z, &racer->section, hit, &found, &kind);
        if (racer->pos.y == 1.1754942e-38f) {
            racer->pos.y = path->right[near].y * f + path->left[near].y * (1.0f - f);
        }
        racer->pos.y -= racer->body->dims[1] * 1.25f;
        racer->pos.y += racer->body->rearY;
        PathSnapNearest(racer);
        racer->roadPos = PathRoadFraction(racer);
        MtxEulerTransAndInv(racer->body->angle, &racer->pos.x, gRacerMatrices + racer->index * 0x30, gRacerInvMtx + racer->index * 0x30);
        gRacerMtxPtrs[racer->index] = gRacerMatrices + racer->index * 0x30;
        gRacerInvMtxPtrs[racer->index] = gRacerInvMtx + racer->index * 0x30;
        cell = racer->section;
    }
    for (i = 0; i < gNumRacers; i++) {
        racer = &gRacers[i];
        racer->place = gNumRacers - 1 - i;
        racer->aiState = racer->aiState | (racer->place << 24) | 0xFF0000;
        gRacersByPlace[racer->place] = racer;
        PathSelectCurrent(racer);
        if (gAiPacing != 0 && !(racer->flags & 1)) {
            racer->speedBonus = gAiPaceTable[racer->place].speedBonus + gAiDifficultyPace[gAiDifficulty].bias;
            racer->torqueScale = gAiPaceTable[racer->place].torqueScale + gAiDifficultyPace[gAiDifficulty].bias;
            if (gAiDifficulty >= 3 && racer->place == 0) {
                racer->speedBonus += -0.02f;
                racer->torqueScale += -0.02f;
            }
            if (gGameMode == 1) {
                if (racer->place == 7) {
                    racer->aiState &= 0xFF00FFFF;
                }
                racer->speedBonus = gAiPaceTable[0].speedBonus + gAiDifficultyPace[gAiDifficulty].bias;
                racer->torqueScale = gAiPaceTable[0].torqueScale + gAiDifficultyPace[gAiDifficulty].bias;
            }
        }
        if (gCurPath->dist[near] + gCurPath->baseDist >= gStartLineDist) {
            RacerCountLap(racer);
        }
    }
    gNextCheckpoint = 0;
    gCheckpointBonusIdx = 0;
}
