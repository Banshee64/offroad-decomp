/* kmc-flags: -g */
#include "offroad_types.h"

typedef signed char s8;

typedef struct {
    u32 flags;
    float *bounds;
    u8 unk8[0x14 - 0x8];
    float x;
    float y;
    float z;
    s32 angle;
} Shape;

typedef struct {
    u8 unk0[0xC];
    s32 index;
} Surface;

typedef struct {
    s32 unk0;
    float y;
} Level;

extern float gCollLocalProbe[3];
extern float D_8012C1F8;
extern s32 gCollNormalsOffset;
extern s32 gObjLastAlloc;
extern float *gCollNormalOut;
extern float *gXformVertsPtr;
extern Surface *gCollHitFace;
extern Level *gCollHitVertex;
extern s8 *gStepSection;
extern float gCollShapeCos;
extern float gCollShapeSin;
extern float gCollProbeX;
extern float gCollProbeZ;
extern float AngleSinCosLerp(s32, float *);
extern void CollFindFace28(float *, s32);
extern float FloatRecipSafe(float);

/* Ground height under (x, z) for a shape: like CollShapeHeightLocal, but takes
   world coordinates and, unless `local` is set, first rotates them into the
   shape's frame with AngleSinCosLerp (cos returned, sin to gCollShapeCos), and
   calls CollFindFace28 to select the surface (hit flag in gObjLastAlloc). */
float CollShapeHeightMesh(float x, float z, Shape *shape, s32 d, s32 local)
{
    s32 outside;
    s32 n;
    s8 *normal;
    float *p;
    float *cam;
    float base;
    float c;
    float nx;
    float ny;
    float pz;
    float dx;
    float dz;
    float xlo;

    gCollProbeX = x;
    gCollProbeZ = z;
    if (local) {
        x -= shape->x;
        p = shape->bounds;
        z -= shape->z;
    } else {
        p = shape->bounds;
        nx = AngleSinCosLerp(shape->angle, &gCollShapeCos);
        x = gCollProbeX;
        x -= shape->x;
        base = gCollShapeCos;
        z = gCollProbeZ;
        z -= shape->z;
        ny = nx * x;
        x *= base;
        c = nx * z;
        z *= base;
        x = c - x;
        z += ny;
        gCollShapeSin = nx;
        z = 0.0f - z;
    }
    outside = 0;
    xlo = p[1] + x;
    pz = p[3] + z;
    if (!(xlo > 0.0f)) {
        nx = p[4] + x;
        if (nx < 1.0f) {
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
                CollFindFace28(p, n);
                normal = gStepSection;
                base = gCollHitVertex->y;
                base += D_8012C1F8;
                n = gCollHitFace->index;
                if (gObjLastAlloc != 0) {
                    normal += (n >> 16) * 4;
                    normal += gCollNormalsOffset;
                    n = shape->flags;
                    p = gCollNormalOut;
                    cam = gXformVertsPtr;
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
                        p++;
                        nx = normal[3] * 0.0078125f;
                        ny = normal[2] * 0.0078125f;
                        dx = gCollShapeCos;
                        x = dx * nx;
                        dz = gCollShapeSin;
                        nx *= dz;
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
