/* kmc-flags: -g */
#include "offroad_types.h"

typedef signed char s8;

typedef struct {
    u32 flags;
    s32 unk4;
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

extern float gCollLocalProbe[3];
extern float D_8012C1F8;
extern s32 gCollNormalsOffset;
extern float *gCollNormalOut;
extern float *gXformVertsPtr;
extern Surface *gCollHitFace;
extern Level *gCollHitVertex;
extern s8 *gStepSection;
extern float gCollShapeCos;
extern float gCollShapeSin;
extern float gCollProbeX;
extern float gCollProbeZ;
extern s32 CollFindFace24(float *);
extern float FloatRecipSafe(float);

/* Ground height under (x, z) for a shape's surface: rejects points outside
   the bounds p[1..6], selects the surface normal into gCollNormalOut (rotated by
   the cached cos/sin when the shape is not axis-aligned) and returns the
   plane height above the level base, or 1.1754942e-38f (FLT_MIN) on a miss.
   The retail source reuses a few float temporaries for every role; the
   register allocation depends on that reuse. */
float CollShapeHeightLocal(float x, float z, s32 *record, s32 d, Shape *shape, float *p)
{
    s32 outside;
    s32 n;
    s8 *normal;
    float *cam;
    float base;
    float c;
    float nx;
    float ny;
    float pz;
    float dx;
    float dz;
    float xlo;

    outside = 0;
    xlo = p[1] + x;
    pz = p[3] + z;
    if (!(xlo > 0.0f)) {
        nx = p[4] + x;
        if (nx < 0.0f) {
            outside = 1;
        }
        nx = p[6] + z;
        if (!(pz > 0.0f)) {
            if (nx < 0.0f) {
                outside = 1;
            }
            ny = shape->y;
            gCollLocalProbe[0] = x;
            D_8012C1F8 = ny;
            if (outside == 0) {
                gCollLocalProbe[2] = z;
                n = ((s32 *)p)[7];
                n++;
                gCollNormalsOffset = n * 12;
                if (CollFindFace24(p) != 0) {
                    n = gCollHitFace->index;
                    normal = gStepSection;
                    base = gCollHitVertex->y;
                    p = gCollNormalOut;
                    base += D_8012C1F8;
                    cam = gXformVertsPtr;
                    normal += n * 4;
                    n = shape->flags;
                    normal += gCollNormalsOffset;
                    if (n & 1) {
                        nx = normal[3] * 0.0078125f;
                        ny = normal[2] * 0.0078125f;
                        p[0] = nx;
                        nx = normal[1] * 0.0078125f;
                        p++;
                        p[0] = ny;
                        p[1] = nx;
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
                        pz = cam[1];
                        pz -= gCollLocalProbe[2];
                        x = dx * nx;
                        z = dz * pz;
                        pz *= dx;
                        dz *= nx;
                        dx = x + z;
                        dz = pz - dz;
                        dx += shape->x;
                        dz += shape->z;
                        dx -= gCollProbeX;
                        dz -= gCollProbeZ;
                    }
                    c = FloatRecipSafe(p[0]);
                    pz = p[-1] * dx;
                    x = p[1] * dz;
                    x += pz;
                    nx = c * x;
                    return nx + base;
                }
            }
        }
    }
    return 1.1754942e-38f;
}
