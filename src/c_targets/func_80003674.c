/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    float x, y, z;
} Vec3f;

typedef struct Player Player;
struct Player {
    s32 flags;
    u8 pad4[0xC];
    s32 *body;
    void (*unk14)(Player *);
    u8 pad18[0x1C];
    s32 section;
    u8 pad38[0x18];
    s32 pathDist;
    s32 progress;
    u8 pad58[0x4];
    float roadPos;
    u8 pad60[0x10];
    Vec3f unk70;
    u8 pad7C[0xF8];
    s32 unk174;
    u8 pad178[0x64];
    s32 unk1DC;
    u8 pad1E0[0xD8];
    float catchUpBoost;
    u8 pad2BC[0x10];
    float unk2CC;
    float unk2D0;
    u8 pad2D4[0x4];
    float unk2D8;
    float unk2DC;
    u8 pad2E0[0x4];
    float unk2E4;
    Vec3f unk2E8;
}; /* 0x2F4 bytes */

typedef struct {
    s32 flags;
    u8 unk4[12];
} Entry103AFC; /* 16 bytes */

extern u32 *gCurrentTask; /* current scheduler context */
extern Player gRacers[];
extern Player *gRacersByPlace[];
extern Player *D_800970D0;
extern Entry103AFC *gTrackSections;
extern s32 D_800CF608, D_8006D18C, gFrameTicks, gPhysicsSubsteps;
extern float D_8006D190[16];
extern float D_8006D188, gPhysicsStep;
extern s32 D_801000FC, gRaceStarted, D_80101D54, gNumRacers;
extern float D_80088064, gDifficulty, D_80101B24;
extern s32 D_8008805C, D_80088060;
extern s16 D_8006BFC6;
extern void PathSelectCurrent(Player *), PathUpdateProgress(Player *);
extern float PathRoadFraction(Player *);
extern void RacerCheckCheckpoint(Player *, s32);
extern void func_80003CC8(Player *), RacerVelTowardPath(Player *);
extern void TaskSetNext(u32 callback, s32 delay);

/* Per-frame player physics task. Advances the frame-time ring (D_8006D190),
   handles the catch-up mode (D_801000FC: picks the first active player in
   gRacersByPlace as leader and computes each trailing player's boost into
   unk2B8), then for every player saves the previous position, runs the
   physics step with the boost temporarily applied to the tuning fields,
   and fires lap/checkpoint callbacks when unk174/unk1DC change. */
void RacerPhysicsTask(void)
{
    s32 i;
    Player *p;

    D_800CF608 = 0;
    D_8006D188 = D_8006D190[D_8006D18C] + 750.0f;
    D_8006D18C = (D_8006D18C + 1) & 0xF;
    gPhysicsSubsteps = gFrameTicks;
    gPhysicsStep = 1.0f;
    if (gFrameTicks >= 5) {
        gPhysicsSubsteps = 4;
    }
    D_801000FC = gRaceStarted;
    if (D_801000FC != 0) {
        if ((D_80101D54 -= gFrameTicks) <= 0) {
            while ((D_80101D54 += 2) <= 0) {
            }
        } else {
            D_801000FC = 0;
        }
        D_800970D0 = 0;
        for (i = 0; D_800970D0 == 0 && i < gNumRacers; i++) {
            if (gRacersByPlace[i]->flags & 1) {
                D_800970D0 = gRacersByPlace[i];
            }
        }
    }
    for (i = 0; i < gNumRacers; i++) {
        p = &gRacers[i];
        p->unk2E8 = p->unk70;
    }
    for (i = 0; i < gNumRacers; i++) {
        p = &gRacers[i];
        if (D_801000FC != 0 && !(p->flags & 8) && D_800970D0 != 0) {
            if ((D_80088064 = D_800970D0->progress - p->progress) < 0.0f) {
                D_80088064 = 0.0f;
            }
            if ((D_80088064 *= 2.6041667e-5f) > 1.0f) {
                D_80088064 = 1.0f;
            }
            if (D_8006BFC6 == 0 && !(p->flags & 1)) {
                D_80088064 *= gDifficulty * 0.65f + 0.35f;
            }
            if ((D_80088064 -= p->catchUpBoost) < 0.0f) D_80088064 *= 0.01f; else D_80088064 *= 0.3f;
            p->catchUpBoost += D_80088064;
        } else {
            p->catchUpBoost = 0.0f;
        }
        D_8008805C = p->unk174;
        D_80088060 = p->unk1DC;
        PathSelectCurrent(p);
        D_80088064 = p->catchUpBoost;
        p->unk2D8 += D_80088064 * 0.1f;
        p->unk2D0 += D_80088064 * 0.3f;
        p->unk2CC += D_80088064 * 0.25f;
        p->unk2DC -= D_80088064 * 0.2f;
        if (D_8006BFC6 == 0) {
            p->unk2E4 += D_80088064 * ((1.0f - D_80101B24) * 7.822222f + 62.577778f);
        }
        if (p->unk14 != 0) {
            p->unk14(p);
        }
        p->unk2D8 -= D_80088064 * 0.1f;
        p->unk2D0 -= D_80088064 * 0.3f;
        p->unk2CC -= D_80088064 * 0.25f;
        p->unk2DC += D_80088064 * 0.2f;
        if (D_8006BFC6 == 0) {
            p->unk2E4 -= D_80088064 * ((1.0f - D_80101B24) * 7.822222f + 62.577778f);
        }
        PathUpdateProgress(p);
        p->roadPos = PathRoadFraction(p);
        p->body[8] = p->pathDist;
        if (!(p->flags & 8)) {
            if (D_8008805C != p->unk174) {
                RacerCheckCheckpoint(p, p->unk174);
                if (D_8008805C > p->unk174 && (p->flags & 0x100)) {
                    func_80003CC8(p);
                }
            } else if (D_80088060 != p->unk1DC) {
                RacerCheckCheckpoint(p, p->unk1DC);
                if (D_80088060 > p->unk1DC && (p->flags & 0x100)) {
                    func_80003CC8(p);
                }
            }
            if (gTrackSections[p->section].flags & 8) {
                RacerVelTowardPath(p);
            }
        }
    }
    TaskSetNext(gCurrentTask[1], 1);
}
