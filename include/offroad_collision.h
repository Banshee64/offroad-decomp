#ifndef OFFROAD_COLLISION_H
#define OFFROAD_COLLISION_H

#include "offroad_track.h"

/*
 * Track collision: the section records (gTrackSections), each section's
 * item block, the 0x24-byte static items in it (ground triangles, props,
 * guard-rail points), the faces of a collision mesh, and the wheels' shared
 * ground lists. Item and object models are SceneModels: radius is the reach
 * test, min/max the box (gCollBounds is the racer's own model).
 */

/* The section records, their data blocks and the static items in them
 * are TrackSection, TrackSectionData and TrackItem (offroad_track.h). */

/* A face of a collision (or marker) mesh, SceneModel.faces, 0x18 bytes.
 * Words pack two halfwords; read the top half with FACE_HI and the low
 * half with FACE_LO (MarkerDraw masks the word with gLow16Mask). */
typedef struct CollFace {
    /* 0x00 */ s32 tex; /* top half: sheet index (MarkerDraw) */
    /* 0x04 */ s32 uv01; /* corner 0 and 1 texture coordinates, bytes s0, t0, s1, t1 from the low end (DrawFace.uv01) */
    /* 0x08 */ s32 uv23; /* corners 2 and 3 */
    /* 0x0C */ s32 normal; /* top half: normal index (COLL_FACE_NORMAL);
                            * MarkerDraw adds the word to the palette */
    /* 0x10 */ s32 vert[2]; /* corner offsets: top half corner 1 (3), low
                             * half corner 0 (2); corners 2 and 3 equal for
                             * a triangle (CollPointInFace) */
} CollFace; /* 0x18 bytes */

#define FACE_HI(w) (*(s16 *)&(w))
#define FACE_LO(w) (((u16 *)&(w))[1])
#define COLL_FACE_NORMAL(f) FACE_HI((f)->normal)

/* CollGroundHeight(Skip) store the hit cell's index here (0 on a miss);
 * callers pass it to ObjFindTaggedInList. */
extern s32 gCollHitCellIndex;
/* The bounce/hop/slide tasks' read of it: retail keeps that load after the
 * task-record stores just before it, which GCC 2.7 does only for an
 * in-struct read (as an array element is), so they read it through this
 * one-member record view. */
#define COLL_HIT_CELL_ELEM (((struct { s32 index; } *)&gCollHitCellIndex)->index)

/* WheelFindGround's lists of the distinct triangles (gWheelTriSetPtr)
 * or objects (gWheelObjSetPtr) the wheels stood on last frame. */
typedef struct CollWheelSet {
    /* 0x00 */ void *item[8];
    /* 0x20 */ s32 section[8]; /* the wheel's section when it was added */
    /* 0x40 */ s32 count[8]; /* wheels on it; their groundKeys are in the
                              * matching gWheel*WheelLists list */
} CollWheelSet; /* 0x60 bytes */

/* Ground height queries and their face cache (0x8003D0A0-0x80040C68). */
extern s32 CollFindFace(SceneModel *model); /* 1 when the probe lies inside one of the model's faces (offset in gCollHitFaceOffset) */
extern s32 CollFindFaceCached(SceneModel *model, s32 count); /* tries the count cached offsets first */
extern s32 CollFindFace28(SceneModel *model);
extern s32 CollFindFace24(SceneModel *model);
extern s32 CollFindFace28Cached(SceneModel *model);
extern s32 CollFindFace24Cached(SceneModel *model);
extern s32 CollPointInFace(CollFace *face, float *points, float facing);
extern u32 gCollFaceStride; /* face record size for CollFindFace: 24 or 28 */
extern s32 gCollHitFaceOffset; /* byte offset of the face CollFindFace hit */
extern s32 gCollFaceCacheCount;
extern s32 *gCollFaceCache; /* cached face offsets for CollFindFaceCached */
extern float CollGroundHeight(float x, float z, s32 *section, void *normalOut, TrackItem **hitItem, s32 *hitFace); /* FLT_MIN on a miss; normalOut takes three floats; *hitItem is also the cache tried first */
extern float CollGroundHeightSkip(float x, float z, s32 *section, void *normalOut, TrackItem **hitItem, s32 *hitFace); /* as CollGroundHeight, through the cell grid */
extern float CollContactHeight(float x, float z, TrackItem *shape, float *normalOut, float *pointOut);
extern float CollObjContactHeight(float x, float z, SceneObject *body, float *normalOut, float *pointOut);
extern float CollShapeHeightLocal(float x, float z, TrackItem *unusedShape, float *unusedNormalOut, TrackItem *shape, float *model); /* model: the shape's SceneModel, read as words */
extern float CollShapeHeightRot(float unusedX, float unusedZ, TrackItem *unusedShape, float *normalOut, TrackItem *object);
extern float CollShapeHeightMesh(float x, float z, TrackItem *shape, float *unusedNormalOut, s32 local);
extern float CollContactHeightLocal(float x, float z, TrackItem *unusedShape, float *unusedNormalOut, float *unusedPointOut, TrackItem *shape, float *model);
extern float CollContactHeightRot(float unusedX, float unusedZ, TrackItem *unusedShape, float *normalOut, float *pointOut, TrackItem *object);
extern float CollObjMeshHeight(float x, float z, SceneObject *unusedBody, float *unusedNormalOut, float *unusedPointOut, SceneObject *body, float *model);
extern float CollItemHeightYaw(float x, float z, TrackItem *shape, float *unusedNormalOut, float *unusedPointOut, s32 mode);
extern float CollObjHeightYaw(float x, float z, SceneObject *body, float *normalOut, float *pointOut, s32 flags);
extern float CollShapeHeightAny(float x, float z, TrackItem *record, float *normalOut);
extern float CollSectionItemsHeight(float x, float z, s32 *section, float *normalOut, s32 *unusedFace); /* FLT_MIN on a miss */
extern float *gCollNormalOut; /* where the current query writes the surface normal */
extern float *gCollPointOut; /* where the current query writes the contact point */
extern void *gCollLastItem; /* CollGroundHeight(Skip): the caller's hit-item slot (TrackItem **); the wheel scan 8003D0A0: its current TrackItem * */
extern RacerVec3 *gCollHitVertex; /* first corner of the face CollPointInFace hit */
extern float CollObjHeightRotated(float x, float z, SceneObject *unusedBody, float *normalOut, float *pointOut, SceneObject *body, u32 flags); /* parked as asm */

#endif
