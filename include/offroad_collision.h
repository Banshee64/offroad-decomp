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

/* WheelFindGround's lists of the distinct triangles (gWheelTriSetPtr)
 * or objects (gWheelObjSetPtr) the wheels stood on last frame. */
typedef struct CollWheelSet {
    /* 0x00 */ void *item[8];
    /* 0x20 */ s32 section[8]; /* the wheel's section when it was added */
    /* 0x40 */ s32 count[8]; /* wheels on it; their groundKeys are in the
                              * matching gWheel*WheelLists list */
} CollWheelSet; /* 0x60 bytes */

#endif
