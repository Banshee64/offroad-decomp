#ifndef OFFROAD_SCENE_H
#define OFFROAD_SCENE_H

#include "offroad_racer.h"

/*
 * Scene objects and cameras. Member names follow tools/ngcc/fields.tsv;
 * pointer members point to incomplete structs that a source file may
 * complete locally (struct SceneTask { ... };).
 */

struct SceneTask;

/* An object's model header. The two corners are the model's bounding box
 * (min holds negative extents: RacerUpdateCells clamps to min.x * -0.8),
 * so max.y is the model's top (markers float 64 units above it). */
typedef struct SceneModel {
    /* 0x00 */ float radius;
    /* 0x04 */ RacerVec3 min;
    /* 0x10 */ RacerVec3 max;
    /* 0x1C */ s32 lastVert;
    /* 0x20 */ float *verts;
    /* 0x24 */ s32 lastNormal; /* last index of the packed normals (s8 x, y, z, pad) after the vertices */
    /* 0x28 */ s32 lastFace;
    /* 0x2C */ void *faces;
} SceneModel;

/* A scene object (trucks' parts, props, markers, particles). Every object
 * starts with this 0x60-byte layout; truck objects (0xEC) extend it. Objects
 * sit on lists through next/listNext; the angles are pitch, yaw, roll. */
typedef struct SceneObject {
    /* 0x00 */ struct SceneObject *next;
    /* 0x04 */ struct SceneObject *listNext;
    /* 0x08 */ s32 slot; /* index from ObjFindTagged (<0: none); owner pointer in some kinds */
    /* 0x0C */ struct SceneObject *link;
    /* 0x10 */ s32 prevSlot;
    /* 0x14 */ u32 flags;
    /* 0x18 */ u32 tag;
    /* 0x1C */ s32 kind;
    /* 0x20 */ s32 progress;
    /* 0x24 */ s32 cameraDelta; /* progress minus the view's camera track distance, wrapped (render loop) */
    /* 0x28 */ s32 viewDepth[2]; /* depth key per view, from the object render loop */
    /* 0x30 */ RacerVec3 pos;
    /* 0x3C */ s32 angle[3];
    /* 0x48 */ s32 paletteTable; /* u32 palette offsets in colours, indexed by face byte 1 */
    /* 0x4C */ s32 paletteBase; /* RGBA5551 palettes: palette = base + 2 * table[i] */
    /* 0x50 */ s32 imageBase; /* CI4 image: image = base + 128 * face row */
    /* 0x54 */ struct SceneModel *model;
    /* 0x58 */ struct SceneTask *task;
    /* 0x5C */ u32 alpha;
} SceneObject; /* 0x60 bytes */

/* Halfword views of tag and kind, read with lhu by some kinds. The tag's
 * high half is the object's track section ((section << 16) | 0x8000);
 * for props the kind's high half is the placement index. */
#define OBJ_TAG_HI(o) (*(u16 *)&(o)->tag)
#define OBJ_KIND_HI(o) (*(u16 *)&(o)->kind)
/* Bytes of a placed object's tag ((index << 24) | (section << 16) | 0x8000):
 * the placement index (read signed) and the section. */
#define OBJ_TAG_INDEX(o) (((signed char *)&(o)->tag)[0])
#define OBJ_SECTION(o) (((u8 *)&(o)->tag)[1])

/* A 3x4 float matrix: rotation rows with the translation in column 3
 * (MtxEuler, gRacerMatrices, gModelViewMtx). */
/* A 3x4 matrix: rotation rows with the translation in column 3. */
typedef struct MtxF34 {
    float m[3][4];
} MtxF34; /* 0x30 bytes */

/* One view's camera (gCameras holds two). The angles are pitch, yaw, roll
 * (MtxEuler: angle[0] rotates about x, angle[1] about the vertical y). */
typedef struct Camera {
    /* 0x00 */ s32 angle[3];
    /* 0x0C */ float mtx[3][4]; /* view rotation rows, translation in column 3 */
    /* 0x3C */ RacerVec3 eye;
} Camera; /* 0x48 bytes */

/* One wheel in a truck body (0x14 bytes); the render loop draws the
 * wheel model at this body-frame position (ObjDrawWheel, ObjXformWheel). */
typedef struct BodyWheel {
    /* 0x00 */ float x; /* lateral offset (roll arm in RacerPhysicsDrive) */
    /* 0x04 */ float y; /* copy of RacerWheel.localY (RacerSyncBody) */
    /* 0x08 */ void *model; /* LOD wheel model from the truck template (VehObjAlloc):
                             * seven header words (radius first) and three LOD
                             * records, offroad_model_geometry.h */
    /* 0x0C */ struct SceneObject *sprites; /* pending particle sprites: ParticleUpdateTask
                                          * pushes them, ObjDrawWheel draws and clears it */
    /* 0x10 */ float restY; /* VehObjReset sets it to the rest height, as y */
} BodyWheel; /* 0x14 bytes */

/* A truck's body object (Racer.body, gCurRacerBody, gCameraTargets): a
 * scene object (same 0x60-byte head, same member names) extended with the
 * wheel and chassis state that RacerSyncBody writes and the object render
 * loop reads. The angle spin fields are stepped by BodyAngleStep. */
struct RacerBody {
    /* 0x00 */ struct SceneObject *next;
    /* 0x04 */ struct SceneObject *listNext;
    /* 0x08 */ s32 slot;
    /* 0x0C */ struct SceneObject *link;
    /* 0x10 */ s32 prevSlot;
    /* 0x14 */ u32 flags;
    /* 0x18 */ u32 tag;
    /* 0x1C */ s32 kind;
    /* 0x20 */ s32 progress;
    /* 0x24 */ s32 cameraDelta;
    /* 0x28 */ s32 viewDepth[2];
    /* 0x30 */ RacerVec3 pos;
    /* 0x3C */ s32 angle[3]; /* pitch, yaw (the heading), roll */
    /* 0x48 */ s32 paletteTable; /* u32 palette offsets in colours, indexed by face byte 1 */
    /* 0x4C */ s32 paletteBase; /* RGBA5551 palettes: palette = base + 2 * table[i] */
    /* 0x50 */ s32 imageBase; /* CI4 image: image = base + 128 * face row */
    /* 0x54 */ struct SceneModel *model;
    /* 0x58 */ struct SceneTask *task;
    /* 0x5C */ u32 alpha;
    /* 0x60 */ float *dims; /* dims[0]: base height subtracted from wheel heights */
    /* 0x64 */ s32 steerAngle; /* front wheels' yaw: steer * 3 * params */
    /* 0x68 */ s32 frontSpin; /* front wheels' pitch (rolling angle) */
    /* 0x6C */ float frontZ; /* front axle offset along the body's z */
    /* 0x70 */ float frontY; /* front axle offset along y; BodyAngleStep's limit */
    /* 0x74 */ s32 rearSpin;
    /* 0x78 */ float rearZ;
    /* 0x7C */ float rearY;
    /* 0x80 */ BodyWheel wheel[4];
    /* 0xD0 */ void *partModel; /* model ObjDrawPlaneCulledPart draws at chassisPos/chassisAngle */
    /* 0xD4 */ RacerVec3 chassisPos; /* centroid of the four wheel positions */
    /* 0xE0 */ s32 chassisAngle[3]; /* pitch, yaw, roll of the chassis */
};
typedef struct RacerBody RacerBody; /* 0xEC bytes */

/* ---- Racer matrices (MtxEulerTransAndInv builds both per racer) ---- */

/* Per-racer body-to-world matrices and their inverses, indexed by
 * Racer.index (ROM pointers to the arrays), the per-racer pointers to
 * them, and the current racer's pair during physics. */
extern MtxF34 *gRacerMatrices;
extern MtxF34 *gRacerInvMtx;
extern MtxF34 **gRacerMtxPtrs;
extern MtxF34 **gRacerInvMtxPtrs;
extern MtxF34 *gCurRacerMtx;
extern MtxF34 *gCurRacerInvMtx;
extern RacerBody *gCurRacerBody; /* the current racer's body during physics */
/* The colliding racer's matrix (&gRacerMatrices[index]) during collision. */
extern MtxF34 *gCollRacerMtx;
/* Shared scratch rotation (ROM pointer): MtxEuler fills it for collision,
 * cameras and moving objects. */
extern MtxF34 *gScratchMtx;

/* Collision: the object being tested (a prop, or the moving racer's body
 * in RacerMoveCollide). */
extern SceneObject *gCollObj;
/* The current racer's mean ground normal over its touching wheels (physics). */
extern RacerVec3 gRacerGroundNormal;

/* Sound helpers keyed by racer or body (mode 3 only): play soundId at
 * `level` for the player driving `racer`, or whose truck body is `obj`
 * (quieter in camera modes 1 and 2); 1 when a player matched. */
extern s32 SoundPlayAtRacer(s32 soundId, Racer *racer, s32 level);
extern s32 SoundPlayAtPlayerBody(s32 soundId, SceneObject *obj, s32 level);

/* Box corners (0x8004C190) */
extern RacerVec3 *BoxLowestCorner(SceneModel *model, MtxF34 *matrix); /* corners go to gSubXformVertsPtr; returns the lowest */

#endif
