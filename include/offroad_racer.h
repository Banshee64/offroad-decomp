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
                              * RacerBody.wheel[i].y */
    /* 0x14 */ float radius; /* wheel rpm = speed / radius */
    /* 0x18 */ float compression; /* suspension compression, clamped at 0 */
    /* 0x1C */ RacerVec3 worldPos;
    /* 0x28 */ RacerVec3 normal;
    /* 0x34 */ RacerVec3 groundPoint;
    /* 0x40 */ float groundHeight;
    /* 0x44 */ s32 unk44; /* cleared on reset */
    /* 0x48 */ s32 surface;
    /* 0x4C */ u32 surfaceFlags;
    /* 0x50 */ u32 terrainFlags; /* ORed into gCameraTerrainFlags */
    /* 0x54 */ void *groundObj;
    /* 0x58 */ void *groundTri;
    /* 0x5C */ s32 cell;
    /* 0x60 */ s32 groundKey; /* last ground hit (triangle or object) for WheelFindGround; -1 on reset */
    /* 0x64 */ s32 missCount;
} RacerWheel; /* 0x68 bytes */

/* A truck's tuning record (Racer.params, gCurRacerParams). Names follow
 * RacerPhysicsDrive and the crash and pre-race physics. Front and rear
 * values come in pairs; masses are weights (gravity is the 1.1 factor). */
typedef struct RacerParams {
    /* 0x00 */ float frontMountY; /* wheel localY = mountY - suspLen */
    /* 0x04 */ float frontSuspMin;
    /* 0x08 */ float frontSuspMax;
    /* 0x0C */ float rearMountY;
    /* 0x10 */ float rearSuspMin;
    /* 0x14 */ float rearSuspMax;
    /* 0x18 */ float frontMass; /* static load: wheel load - frontMass * 1.1 */
    /* 0x1C */ float frontWheelInertia; /* spin * inertia / radius feeds back into torque */
    /* 0x20 */ float frontTorqueSplit; /* share of drive and brake torque */
    /* 0x24 */ float rearMass;
    /* 0x28 */ float rearWheelInertia;
    /* 0x2C */ float rearTorqueSplit;
    /* 0x30 */ float cgHeight; /* load transfer: (axleZ * cos + cgHeight * sin) / wheelbase */
    /* 0x34 */ float frontAxleZ;
    /* 0x38 */ float rearAxleZ; /* negative */
    /* 0x3C */ float wheelbase; /* = 1 / invWheelbase in all 11 RacerParams tables (12 trucks; trucks 2 and 9 share one); arm of the pitch torque */
    /* 0x40 */ float invWheelbase;
    /* 0x44 */ float frontHalfTrack; /* roll torque arms */
    /* 0x48 */ float frontGrip;
    /* 0x4C */ float rearHalfTrack;
    /* 0x50 */ float rearGrip;
    /* 0x54 */ float steerRange; /* steerAngle = steer * steerRange * 4 */
    /* 0x58 */ float dragScale;
    /* 0x5C */ float tyreAdjust; /* blends gSurfaceGripTyreAdj into the surface grip */
    /* 0x60 */ float bumpWeight; /* collision response: speed share between trucks */
    /* 0x64 */ float bodyMass; /* gTotalWheelLoad = -bodyMass * 1.1 */
    /* 0x68 */ float pitchDamping;
    /* 0x6C */ float invInertiaX; /* angAccel = torque * invInertia */
    /* 0x70 */ float yawDamping;
    /* 0x74 */ float invInertiaY;
    /* 0x78 */ float rollDamping;
    /* 0x7C */ float invInertiaZ; /* also gear 0's ratio slot: gearRatio[gear - 1] */
    /* 0x80 */ float gearRatio[4]; /* gears 1-4; reverse uses gear 1 * -1.5 */
    /* 0x90 */ float engineTorque; /* scales the engine torque curve */
    /* 0x94 */ float frontSpring; /* suspension force = suspLen * spring */
    /* 0x98 */ float frontBump; /* compression damping (compression > 0) */
    /* 0x9C */ float frontRebound;
    /* 0xA0 */ float rearSpring;
    /* 0xA4 */ float rearBump;
    /* 0xA8 */ float rearRebound;
} RacerParams; /* 0xAC bytes */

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
    /* 0x048 */ u32 aiState; /* AI flags; bits 24-27: AI place (RACER_AI_PLACE_BYTE) */
    /* 0x04C */ struct SceneObject *wheelObj; /* object a wheel is caught on (ObjCloneAttached) */
    /* 0x050 */ s32 pathDist;
    /* 0x054 */ s32 progress;
    /* 0x058 */ float laneTarget;
    /* 0x05C */ float roadPos;
    /* 0x060 */ s32 turnAhead; /* AiSteer: mean change in the path value over the look-ahead points;
                               * AiThrottle eases off as its magnitude nears 0x18000000 */
    /* 0x064 */ s32 place;
    /* 0x068 */ s32 lap;
    /* 0x06C */ struct RacerParams *params;
    /* 0x070 */ RacerVec3 pos;
    /* 0x07C */ RacerVec3 vel;
    /* 0x088 */ RacerVec3 accel;
    /* 0x094 */ float angle[3]; /* pitch, yaw, roll */
    /* 0x0A0 */ RacerVec3 angVel;
    /* 0x0AC */ RacerVec3 angAccel;
    /* 0x0B8 */ float wheelLoad[4]; /* per-wheel vertical load, eased 0.75/0.25 */
    /* 0x0C8 */ s32 groundedWheels;
    /* 0x0CC */ s32 prevGroundedWheels; /* last frame's contact mask */
    /* 0x0D0 */ s32 twoWheelTime; /* frames on one axle or one side (mask 3, 0xC, 5, 0xA) */
    /* 0x0D4 */ float wheelRpm; /* driven-wheel rpm, eased 0.75/0.25 */
    /* 0x0D8 */ float rpm;
    /* 0x0DC */ float latAccel; /* eased forwardSpeed^2 * curvature (steerAngle * invWheelbase); side load transfer */
    /* 0x0E0 */ float longAccel; /* eased acceleration along the body z row; front/rear load transfer */
    /* 0x0E4 */ float uphill; /* gUphillFactor, eased 0.67/0.33; raises engine pitch */
    /* 0x0E8 */ float forwardSpeed;
    /* 0x0EC */ float sideSpeed;
    /* 0x0F0 */ float speed;
    /* 0x0F4 */ float wheelSpeed; /* ground speed from rpm, gear and wheel radius */
    /* 0x0F8 */ s32 heading;
    /* 0x0FC */ float grip[2]; /* front, rear: recover toward 1.0 (RacerPhysicsDrive);
                                * a launch over 4000 rpm zeroes the rear */
    /* 0x104 */ s32 airTime; /* frames with no wheel down: air-time bonus; RacerRumblePulse fires at 16 */
    /* 0x108 */ s32 edgeClearTime; /* frames since the last track-edge hit (RacerCollideEdge) */
    /* 0x10C */ s32 edgeCorner; /* bounds corner that hit the track edge this frame, -1 none */
    /* 0x110 */ float spinAngle; /* accumulated rotation in degrees (spins, flips) */
    /* 0x114 */ float steerAngle; /* front wheel angle: steer * params * 4 */
    /* 0x118 */ RacerWheel wheel[4];
    /* 0x2B8 */ float catchUpBoost;
    /* 0x2BC */ s32 nitroTimer;
    /* 0x2C0 */ s32 helmetValue;
    /* 0x2C4 */ s32 shiftBoostTimer;
    /* 0x2C8 */ s32 nitroCount;
    /* 0x2CC */ float droopRate; /* (medium) airborne suspension extends by (droopRate * 0.4 + 0.1) * max per step; tuning value[3] */
    /* 0x2D0 */ float boost; /* engine boost: nitro +0.3, catch-up */
    /* 0x2D4 */ float driveRatio; /* final drive multiplier on the gear ratio */
    /* 0x2D8 */ float torqueScale; /* drive torque multiplier: nitro +0.67 */
    /* 0x2DC */ float gripScale; /* tyre force multiplier: nitro -0.15 */
    /* 0x2E0 */ float baseDriveRatio; /* driveRatio restored when nitro ends */
    /* 0x2E4 */ float speedBonus; /* per-place and difficulty bonus (AI) */
    /* 0x2E8 */ RacerVec3 prevPos;
} Racer; /* 0x2F4 bytes */

/* aiState's top byte (big-endian), read as a byte by the AI pacing code;
 * its low nibble is the AI place. */
#define RACER_AI_PLACE_BYTE(r) (*(u8 *)&(r)->aiState)

/* The control block: Racer 0x20-0x2F, and one per pad in gPadControls.
 * AiAutoShift steps its gear. */
typedef struct RacerControls {
    /* 0x00 */ float steer;
    /* 0x04 */ float throttle;
    /* 0x08 */ float brake;
    /* 0x0C */ s32 gear;
} RacerControls;

/* A truck's body assets (gTruckModels[truck], 12 entries;
 * RacerSpawnTruckObjs). The sheet's palette and image bases come from
 * AssetDescUnpack(sheet), once: imageBase != 0 marks the pair as unpacked. */
typedef struct RacerTruckModel {
    /* 0x00 */ u32 bodyTemplate; /* VehObjAlloc's 17-word body template */
    /* 0x04 */ u32 sheet; /* asset descriptor of the body's texture sheet */
    /* 0x08 */ u32 paletteBase; /* -> RacerBody.paletteBase */
    /* 0x0C */ u32 imageBase; /* -> RacerBody.imageBase; cleared before each spawn */
} RacerTruckModel; /* 0x10 bytes */

/* ---- Racer, AI and maths functions and globals ---- */

/* Dot product of a and b in the x/z plane. */
extern float VecDotXZ(RacerVec3 *a, RacerVec3 *b);

/* Computer drivers: AiControl is the per-frame control callback; the rest
 * are its steps. ctrl is the racer's own control block (Racer 0x20) or a
 * pad's (gPadControls). */
extern void AiControl(Racer *racer);
extern void AiAutoShift(Racer *racer, RacerControls *ctrl);
extern void AiSteer(Racer *racer);
extern void AiPickLane(Racer *racer);
extern void AiUpdatePlaceBits(Racer *racer);
extern void AiThrottle(Racer *racer);

/* Racers sorted by race place, leader first (gNumRacers entries). */
extern Racer *gRacersByPlace[];

/* Control callbacks (Racer.controlFunc): RacerStopControl brakes and steers
 * to the road centre, then RacerStopControlStep straightens the wheel. */
extern void RacerStopControl(Racer *racer);
extern void RacerStopControlStep(Racer *racer);

/* Arcade checkpoints: when a player's wheel enters the next checkpoint
 * section of the track, add that checkpoint's time bonus. */
extern void RacerCheckCheckpoint(Racer *racer, u32 section);

/* Nitro: RacerRequestNitro flags the racer 0x10000000 when it holds a
 * nitro and returns 1 once the running one has ended; PlayerNitroButton
 * is the pad action. */
extern s32 RacerRequestNitro(Racer *racer);
extern void PlayerNitroButton(u32 player);
/* Racer flag 0x01000000 while steer, throttle and brake are all past 0.95. */
extern void RacerCheckFullInput(Racer *racer);
/* Wrap the three float angles into one turn; clamp pitch and roll to 90 degrees. */
extern void RacerWrapAngles(Racer *racer);
/* After a spin-out or flip: restart the player's chosen camera mode task. */
extern void RacerRestoreCameraMode(Racer *racer);

/* Wrap *value (a float binary angle) into range and return it as an integer angle. */
extern s32 MathAngleFromFloat(float *value);
/* Low 32 bits of osGetTime (random seeds). */
extern u32 TimeGetLow32(void);

/* Rear axle load (physics scratch, twin of gFrontAxleBaseLoad). */
extern float gRearAxleBaseLoad;

/* Random numbers and vector helpers (0x80045808-0x80046A50, 0x8004C190-0x8004C468) */
extern void MtxRotateVecs(RacerVec3 *input, float *matrix, RacerVec3 *output, u32 count); /* matrix: 3x4, rows of 4 */
extern s32 RandUpTo(u32 limit); /* [0, limit] */
extern s32 RandUpToA(u32 limit); /* [0, limit] */
extern void RandSetIndex(u32 seed); /* both cursors = seed & 0x3FF */
extern float VecArrayMaxAbsX(RacerVec3 *points, s32 count);
extern float VecArrayMaxAbsY(RacerVec3 *points, s32 count);
extern float VecArrayMaxAbsZ(RacerVec3 *points, s32 count);

/* Racers in the race: the record table, grid and player mapping, setup. */
extern Racer gRacers[]; /* every truck in the race, gNumRacers entries */
extern s32 gNumRacers;
extern s32 RacerCountLap(Racer *racer);
extern s32 gPlayerRacers[]; /* racer index of each human player */
extern struct RacerBody *gRacerObjs[]; /* each racer's body object (Racer.body) */
extern float gFrontScrubSum; /* front wheel scrub this frame (physics adds, the HUD clears) */
extern s32 RacerPlayerIndex(Racer *racer); /* player slot driving racer, 0 if none */
extern void RacerInit(Racer *racer, struct RacerBody *body, u32 index);
extern void RacerSpawnTruckObjs(s32 *ids, s32 count); /* one body object per truck id */
extern void AiTruckGroupMark(u32 *flags, s32 key);
extern struct RacerBody *VehObjAlloc(u32 *template); /* body from the 17-word truck template */
extern void TruckLoadAsset(s32 truck);
extern void RacerAttachWheelObj(Racer *racer, u32 surface);
extern void WheelReprojectPlane(s32 *wheels); /* the four RacerWheel records, read as words */

/* Player rumble helpers (0x800469E0-0x80046C68) */
extern s32 RacerFindPlayer(Racer *racer); /* player index, or -1 */
extern void RumbleRacerNitro(Racer *racer, s32 value);
extern void RumbleRacerShort(Racer *racer);

#endif
