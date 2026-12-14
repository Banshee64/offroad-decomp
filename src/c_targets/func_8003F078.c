/* Ground height under a bounded shape (856 bytes). Matching notes:
 * - The output vector pointer `out` is advanced in each branch (`out += 2`
 *   in the then-branch, `out++` in the else-branch). combine folds the
 *   increments into the store offsets, but `out` is then set more than once,
 *   so sched1 no longer sinks its load to the end of the block
 *   (birthing_insn_p); out then conflicts with surf and gets a2, surf a3.
 * - `hit = COLL_FACE_NORMAL(surf);` before `p = gCollNormalOut;`; in the else-branch
 *   out[2] is stored and dz adjusted before out[1].
 */
/* kmc-flags: -g */
#include "offroad_collision.h"

typedef signed char s8;

extern float gCollLocalProbe[3];
extern float gCollItemBaseY;
extern s32 gCollNormalsOffset;
extern CollFace *gCollContactFace;
extern float *gCollPointOut;
extern float *gCollNormalOut;
extern float *gXformVertsPtr;
extern CollFace *gCollHitFace;
extern RacerVec3 *gCollHitVertex;
extern s8 *gStepSection;
extern float gCollShapeCos;
extern float gCollShapeSin;
extern float gCollProbeX;
extern float gCollProbeZ;
extern s32 CollFindFace24Cached(float *);
extern float FloatRecipSafe(float);

/* Ground height under shape-local (x, z) within the model bounds p[1..6]:
 * find the face (CollFindFace24Cached), store the face normal (rotated by
 * the cached cos/sin unless flags bit 0) in gCollNormalOut, the world
 * contact point in gCollPointOut and the face in gCollContactFace, and
 * return the plane height; 1.1754942e-38f (FLT_MIN) on a miss. The three
 * unused arguments mirror the caller's record, normal-out and point-out. */
float CollContactHeightLocal(float x, float z, s32 unusedRecord, s32 unusedNormalOut, s32 unusedPointOut, TrackItem *shape, float *p)
{
    s32 outside;
    s32 hit;
    s8 *normal;
    CollFace *surf;
    RacerVec3 *hitVertex;
    float *xformVert;
    float *out;
    float base;
    float invNy;
    float nx;
    float ny;
    float nz;
    float px;
    float pz;
    float dx;
    float dz;
    float xlo;
    float zlo;
    float xhi;

    outside = 0;
    xlo = p[1] + x;
    zlo = p[3] + z;
    if (!(xlo > 0.0f)) {
        nx = p[4] + x;
        if (nx < 0.0f) {
            outside = 1;
        }
        nx = p[6] + z;
        if (!(zlo > 0.0f)) {
            if (nx < 0.0f) {
                outside = 1;
            }
            ny = shape->pos.y;
            gCollLocalProbe[0] = x;
            gCollItemBaseY = ny;
            if (outside == 0) {
                gCollLocalProbe[2] = z;
                hit = ((s32 *)p)[7];
                hit++;
                gCollNormalsOffset = hit * 12;
                hit = CollFindFace24Cached(p);
                normal = gStepSection;
                hitVertex = gCollHitVertex;
                surf = gCollHitFace;
                if (hit != 0) {
                    base = hitVertex->y;
                    hit = COLL_FACE_NORMAL(surf);
                    p = gCollNormalOut;
                    xformVert = gXformVertsPtr;
                    base += gCollItemBaseY;
                    gCollContactFace = surf;
                    hit = gCollNormalsOffset + hit * 4;
                    normal += hit;
                    hit = shape->flags;
                    out = gCollPointOut;
                    if (hit & 1) {
                        nx = normal[3] * 0.0078125f;
                        ny = normal[2] * 0.0078125f;
                        p[0] = nx;
                        nx = normal[1] * 0.0078125f;
                        p++;
                        p[0] = ny;
                        p[1] = nx;
                        dx = xformVert[0];
                        dz = xformVert[1];
                        dx += gCollProbeX;
                        dz += gCollProbeZ;
                        out[0] = dx;
                        out[1] = base;
                        out += 2;
                        *out = dz;
                        dx = xformVert[0];
                        dz = xformVert[1];
                    } else {
                        nx = normal[3] * 0.0078125f;
                        ny = normal[2] * 0.0078125f;
                        dx = gCollShapeCos;
                        x = dx * nx;
                        dz = gCollShapeSin;
                        nx *= dz;
                        p++;
                        p[0] = ny;
                        ny = normal[1] * 0.0078125f;
                        z = dz * ny;
                        ny *= dx;
                        z += x;
                        ny -= nx;
                        p[-1] = z;
                        p[1] = ny;
                        nx = xformVert[0];
                        nx -= gCollLocalProbe[0];
                        ny = xformVert[1];
                        ny -= gCollLocalProbe[2];
                        x = dx * nx;
                        z = dz * ny;
                        ny *= dx;
                        dz *= nx;
                        dx = x + z;
                        dz = ny - dz;
                        dx += shape->pos.x;
                        dz += shape->pos.z;
                        out[0] = dx;
                        dx -= gCollProbeX;
                        out[2] = dz;
                        dz -= gCollProbeZ;
                        out++;
                        *out = base;
                    }
                    invNy = FloatRecipSafe(p[0]);
                    ny = p[-1] * dx;
                    x = p[1] * dz;
                    x += ny;
                    nx = invNy * x;
                    return nx + base;
                }
            }
        }
    }
    return 1.1754942e-38f;
}
