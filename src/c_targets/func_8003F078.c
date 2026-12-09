/* Ground height under a bounded shape (856 bytes). Matching notes:
 * - The output vector pointer `out` is advanced in each branch (`out += 2`
 *   in the then-branch, `out++` in the else-branch). combine folds the
 *   increments into the store offsets, but `out` is then set more than once,
 *   so sched1 no longer sinks its load to the end of the block
 *   (birthing_insn_p); out then conflicts with surf and gets a2, surf a3.
 * - `hit = surf->index;` before `p = gCollNormalOut;`; in the else-branch
 *   out[2] is stored and dz adjusted before out[1].
 */
/* kmc-flags: -g */
#include "offroad_types.h"

typedef signed char s8;

typedef struct {
    s32 unk0;
    float x0;
    s32 unk8;
    float z0;
    float x1;
    s32 unk14;
    float z1;
    s32 count;
} Bounds;

typedef struct {
    u32 flags;
    Bounds *bounds;
    u8 unk8[0x14 - 0x8];
    float x;
    float y;
    float z;
} Shape;

typedef struct {
    u8 unk0[0xC];
    s16 index;
} Surface;

typedef struct {
    s32 unk0;
    float y;
} Level;

typedef struct {
    float x;
    float y;
    float z;
} Vec3f;

extern float gCollLocalProbe[3];
extern float D_8012C1F8;
extern s32 gCollNormalsOffset;
extern Surface *D_80094B40;
extern float *gCollPointOut;
extern float *gCollNormalOut;
extern float *gXformVertsPtr;
extern Surface *gCollHitFace;
extern Level *gCollHitVertex;
extern s8 *gStepSection;
extern float gCollShapeCos;
extern float gCollShapeSin;
extern float gCollProbeX;
extern float gCollProbeZ;
extern s32 CollFindFace24Cached(float *);
extern float FloatRecipSafe(float);

float CollContactHeightLocal(float x, float z, s32 a, s32 b, s32 d, Shape *shape, float *p)
{
    s32 outside;
    s32 hit;
    s8 *normal;
    Surface *surf;
    Level *lvl;
    float *cam;
    float *out;
    float base;
    float c;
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
            ny = shape->y;
            gCollLocalProbe[0] = x;
            D_8012C1F8 = ny;
            if (outside == 0) {
                gCollLocalProbe[2] = z;
                hit = ((s32 *)p)[7];
                hit++;
                gCollNormalsOffset = hit * 12;
                hit = CollFindFace24Cached(p);
                normal = gStepSection;
                lvl = gCollHitVertex;
                surf = gCollHitFace;
                if (hit != 0) {
                    base = lvl->y;
                    hit = surf->index;
                    p = gCollNormalOut;
                    cam = gXformVertsPtr;
                    base += D_8012C1F8;
                    D_80094B40 = surf;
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
                        dx = cam[0];
                        dz = cam[1];
                        dx += gCollProbeX;
                        dz += gCollProbeZ;
                        out[0] = dx;
                        out[1] = base;
                        out += 2;
                        *out = dz;
                        dx = cam[0];
                        dz = cam[1];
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
                        nx = cam[0];
                        nx -= gCollLocalProbe[0];
                        ny = cam[1];
                        ny -= gCollLocalProbe[2];
                        x = dx * nx;
                        z = dz * ny;
                        ny *= dx;
                        dz *= nx;
                        dx = x + z;
                        dz = ny - dz;
                        dx += shape->x;
                        dz += shape->z;
                        out[0] = dx;
                        dx -= gCollProbeX;
                        out[2] = dz;
                        dz -= gCollProbeZ;
                        out++;
                        *out = base;
                    }
                    c = FloatRecipSafe(p[0]);
                    ny = p[-1] * dx;
                    x = p[1] * dz;
                    x += ny;
                    nx = c * x;
                    return nx + base;
                }
            }
        }
    }
    return 1.1754942e-38f;
}
