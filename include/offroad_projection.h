#ifndef OFFROAD_PROJECTION_H
#define OFFROAD_PROJECTION_H

#include "offroad_draw.h"
#include "offroad_model_geometry.h"

/* First three words are temporary floats, then five words become signed integers.
 * Word five is not written by 80017370; its wider ownership is still unknown. */
typedef union {
    float f[6];
    s32 i[6];
} OffroadProjectedRecord;

extern float D_80103BB8[3][4], D_80102070[3][4];
/* Where the last VecTransformProject left its cursors (ObjXformWheel, ObjDrawAll):
 * gXformCursor the next output record, gXformSrcCursor the next input word;
 * after a model's vertices the source points at its packed s8 normals
 * (ModelDrawBsp reads them). The two words are adjacent: ObjDrawAll stores
 * them as one XformCursor pair (one base, in-struct stores), ObjXformWheel
 * as two globals. */
typedef struct XformCursor {
    /* 0x00 */ OffroadProjectedRecord *dst;
    /* 0x04 */ float *src;
} XformCursor;
extern OffroadProjectedRecord *gXformCursor;
extern float *gXformSrcCursor;
extern void func_8001317C(float (*)[4], float (*)[4], float (*)[4]);
/* Transform vertices last + 1 (from *sourceCursor, xyz floats) by matrix and
 * project them into records at *destinationCursor; both cursors advance. */
extern void VecTransformProject(float matrix[][4], float **sourceCursor, s32 last, OffroadProjectedRecord **destinationCursor);
/* Wheel parts: ObjXformWheel modes 0 (24 vertices) and 1 (4); body and
 * viewMtx go unread. */
extern void ObjXformWheelFull(float height, BodyWheel *wheel, float matrix[][4], RacerBody *body, float viewMtx[][4]);
extern void ObjXformWheelQuad(float height, BodyWheel *wheel, float matrix[][4], RacerBody *body, float viewMtx[][4]);
/* Project the indexed vertices of a stream at height offset y; ObjDrawAll
 * passes the body as a fourth argument, which goes unread. */
extern void ObjXformVertsOffsetY(float y, float vertices[][3], s32 **streamCursor, RacerBody *body);
extern void ObjDrawPlaneCulledPart(SceneObject *owner, OffroadModelSubmesh *model);
extern void func_8001328C(float, float *, float (*)[4], int, int, int);

#endif
