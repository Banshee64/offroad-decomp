#ifndef OFFROAD_RACER_H
#define OFFROAD_RACER_H

#include "offroad_types.h"

/*
 * The racer record: one 0x2F4-byte entry per truck in gRacers (D_80103BF0),
 * players first. Member names follow tools/ngcc/fields.tsv; unknown spans
 * are padNNN. Pointer members point to incomplete structs, so a source file
 * that knows one of them completes it locally (struct RacerBody { ... };).
 *
 * The four wheels start at 0x118 (RacerPhysicsStep and the crash physics
 * point gCurWheel at &wheel[i]); four 0x68-byte wheels end at 0x2B8.
 * Some older sources declared the array at 0x124, i.e. 0xC into each wheel.
 */

struct RacerBody;
struct RacerPath;
struct RacerParams;
struct SceneObject;
struct Racer;

typedef void (*RacerFunc)(struct Racer *);

typedef struct RacerVec3 {
    float x, y, z;
} RacerVec3;

typedef struct RacerWheel {
    /* 0x00 */ u32 flags;
    /* 0x04 */ float spin; /* rolling rate: RacerSyncBody steps the body's wheel spin by it */
    /* 0x08 */ float suspLen;
    /* 0x0C */ float localX; /* wheel position in the body frame */
    /* 0x10 */ float localY; /* vertical: the body's axle offsets are subtracted
                              * from it, and RacerSyncBody copies it into
                              * RacerBody.wheel[i].height */
    /* 0x14 */ float unk14;
    /* 0x18 */ float unk18;
    /* 0x1C */ RacerVec3 worldPos;
    /* 0x28 */ RacerVec3 normal;
    /* 0x34 */ RacerVec3 groundPoint;
    /* 0x40 */ float groundHeight;
    /* 0x44 */ u8 pad44[0x48 - 0x44];
    /* 0x48 */ s32 surface;
    /* 0x4C */ u32 surfaceFlags;
    /* 0x50 */ u32 terrainFlags; /* ORed into gCameraTerrainFlags */
    /* 0x54 */ void *groundObj;
    /* 0x58 */ void *groundTri;
    /* 0x5C */ s32 cell;
    /* 0x60 */ s32 unk60; /* set to -1 on reset */
    /* 0x64 */ s32 missCount;
} RacerWheel; /* 0x68 bytes */

typedef struct Racer {
    /* 0x000 */ u32 flags;
    /* 0x004 */ s32 truck;
    /* 0x008 */ s32 index;
    /* 0x00C */ s32 slot; /* grid slot: indexes gPlayerTuning, gMarkers */
    /* 0x010 */ struct RacerBody *body;
    /* 0x014 */ RacerFunc physicsFunc;
    /* 0x018 */ RacerFunc controlFunc;
    /* 0x01C */ RacerFunc defaultControlFunc;
    /* 0x020 */ float steer;
    /* 0x024 */ float throttle;
    /* 0x028 */ float brake;
    /* 0x02C */ s32 gear;
    /* 0x030 */ s32 controlTimer;
    /* 0x034 */ s32 section;
    /* 0x038 */ struct RacerPath *path;
    /* 0x03C */ s32 prevPathPoint;
    /* 0x040 */ s32 pathPoint;
    /* 0x044 */ s32 pathBranch;
    /* 0x048 */ u32 aiState;
    /* 0x04C */ struct SceneObject *wheelObj; /* object a wheel is caught on (ObjCloneAttached) */
    /* 0x050 */ s32 pathDist;
    /* 0x054 */ s32 progress;
    /* 0x058 */ float laneTarget;
    /* 0x05C */ float roadPos;
    /* 0x060 */ u8 pad60[0x64 - 0x60];
    /* 0x064 */ s32 place;
    /* 0x068 */ s32 lap;
    /* 0x06C */ struct RacerParams *params;
    /* 0x070 */ RacerVec3 pos;
    /* 0x07C */ RacerVec3 vel;
    /* 0x088 */ RacerVec3 accel;
    /* 0x094 */ float angle[3]; /* pitch, yaw, roll */
    /* 0x0A0 */ RacerVec3 angVel;
    /* 0x0AC */ RacerVec3 angAccel;
    /* 0x0B8 */ float unkB8;
    /* 0x0BC */ float unkBC;
    /* 0x0C0 */ float unkC0;
    /* 0x0C4 */ float unkC4;
    /* 0x0C8 */ s32 groundedWheels;
    /* 0x0CC */ s32 unkCC;
    /* 0x0D0 */ s32 unkD0;
    /* 0x0D4 */ float unkD4;
    /* 0x0D8 */ float rpm;
    /* 0x0DC */ float unkDC;
    /* 0x0E0 */ float unkE0;
    /* 0x0E4 */ float unkE4;
    /* 0x0E8 */ float forwardSpeed;
    /* 0x0EC */ float sideSpeed;
    /* 0x0F0 */ float speed;
    /* 0x0F4 */ float unkF4;
    /* 0x0F8 */ s32 heading;
    /* 0x0FC */ float grip[2]; /* front, rear: recover toward 1.0 (RacerPhysicsDrive);
                                * a launch over 4000 rpm zeroes the rear */
    /* 0x104 */ s32 unk104; /* RacerRumblePulse: pulses once it reaches 16 */
    /* 0x108 */ u8 pad108[0x110 - 0x108];
    /* 0x110 */ float unk110;
    /* 0x114 */ float unk114;
    /* 0x118 */ RacerWheel wheel[4];
    /* 0x2B8 */ float catchUpBoost;
    /* 0x2BC */ s32 nitroTimer;
    /* 0x2C0 */ s32 helmetValue;
    /* 0x2C4 */ s32 shiftBoostTimer;
    /* 0x2C8 */ s32 nitroCount;
    /* 0x2CC */ float unk2CC;
    /* 0x2D0 */ float unk2D0;
    /* 0x2D4 */ float unk2D4;
    /* 0x2D8 */ float unk2D8;
    /* 0x2DC */ float unk2DC;
    /* 0x2E0 */ float unk2E0;
    /* 0x2E4 */ float unk2E4;
    /* 0x2E8 */ RacerVec3 prevPos;
} Racer; /* 0x2F4 bytes */

#endif
