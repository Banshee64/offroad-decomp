/* kmc-flags: -g */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_collision.h"
#include "offroad_draw.h"

extern s32 gCollNormalsOffset;
extern float gCollLocalProbe[3];
extern CollFace *gCollHitFace;

/* Return whether the query point (-gCollLocalProbe[0], -gCollLocalProbe[2]) lies
   inside the face's triangle or quad in the X/Z plane (even-odd rule).
   With a nonzero `facing`, faces whose normal Y points the other way are
   rejected. On a hit the face's corners are copied to gXformVertsPtr and the
   face is remembered. The normal address is built in two steps, as retail
   adds gCollNormalsOffset to the vertex base before the normal offset. */
s32 CollPointInFace(CollFace *face, float *points, float facing)
{
    s32 idx[4];
    s32 n;
    s32 i;
    s32 j;
    s32 inside;
    float qx;
    float qz;
    float cz;
    float pz;
    float *out;
    float ny;
    s8 *nrm;

    nrm = (s8 *)points + gCollNormalsOffset;
    nrm += COLL_FACE_NORMAL(face) * 4;
    ny = nrm[2] * 0.0078125f;
    if (facing != 0.0f && ny * facing <= 0.0f) {
        return 0;
    }
    idx[1] = FACE_HI(face->vert[0]);
    idx[0] = FACE_LO(face->vert[0]);
    idx[3] = FACE_HI(face->vert[1]);
    idx[2] = FACE_LO(face->vert[1]);
    n = 4;
    qx = -gCollLocalProbe[0];
    qz = -gCollLocalProbe[2];
    if (idx[2] == idx[3]) {
        n = 3;
    }
    inside = 0;
    for (i = 0, j = n - 1; i < n; j = i++) {
        cz = points[idx[i] + 2];
        pz = points[idx[j] + 2];
        if (((cz <= qz) & (qz < pz)) || ((pz <= qz) & (qz < cz))) {
            if (qx - points[idx[i]]
                < (points[idx[j]] - points[idx[i]]) * (qz - cz) / (pz - cz)) {
                inside = !inside;
            }
        }
    }
    if (inside == 1) {
        out = &gXformVertsPtr->x;
        for (i = 0; i < n; i++) {
            out[i * 2] = gCollLocalProbe[0] + points[idx[i]];
            out[i * 2 + 1] = gCollLocalProbe[2] + points[idx[i] + 2];
        }
        gCollHitFace = face;
        gStepSection = (TrackSection *)points; /* the step-section word doubles as the hit model's vertex base */
        gCollHitVertex = (RacerVec3 *)(points + idx[0]); /* the face's first corner */
    }
    return inside;
}
