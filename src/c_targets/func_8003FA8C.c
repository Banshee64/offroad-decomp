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
extern float *gCollPointOut;
extern float *gCollNormalOut;
extern float *gXformVertsPtr;
extern Surface *gCollHitFace;
extern Level *gCollHitVertex;
extern float gCollShapeCos;
extern float gCollShapeSin;
extern float gCollProbeX;
extern float gCollProbeZ;
extern float AngleSinCosLerp(s32, float *);
extern void CollFindFace28Cached(float *);
extern float FloatRecipSafe(float);

/* Ground height variant of CollShapeHeightMesh that also writes the world-space
   hit point to gCollPointOut. Bit 0 of `mode` selects local coordinates and the
   sign bit forces a miss. Retail adds the surface offset to `normal` without
   ever initialising it (the table base gStepSection is never loaded here); the
   C keeps that so the code matches. */
float CollItemHeightYaw(float x, float z, Shape *shape, s32 d, s32 e, s32 mode)
{
    s32 outside;
    s8 *normal;
    float *p;
    float *cam;
    float *out;
    float base;
    float c;
    float nx;
    float ny;
    float pz;
    float dx;
    float dz;
    float xlo;
    float zlo;

    gCollProbeX = x;
    gCollProbeZ = z;
    if (mode & 1) {
        x = shape->x - x;
        p = shape->bounds;
        z = shape->z - z;
    } else {
        p = shape->bounds;
        nx = AngleSinCosLerp(shape->angle, &gCollShapeCos);
        x = gCollProbeX;
        x -= shape->x;
        base = gCollShapeCos;
        z = gCollProbeZ;
        z -= shape->z;
        pz = nx * x;
        x *= base;
        c = nx * z;
        z *= base;
        x = c - x;
        z += pz;
        gCollShapeSin = nx;
        z = 0.0f - z;
    }
    outside = 0;
    xlo = x + p[1];
    zlo = z + p[3];
    if (!(xlo > 0.0f)) {
        if (mode < 0) {
            outside = 1;
        }
        if (!(zlo > 0.0f)) {
            if (mode < 0) {
                outside = 1;
            }
            ny = shape->y;
            gCollLocalProbe[0] = x;
            D_8012C1F8 = ny;
            if (outside == 0) {
                gCollLocalProbe[2] = z;
                mode = ((s32 *)p)[7];
                mode++;
                gCollNormalsOffset = mode * 12;
                CollFindFace28Cached(p);
                base = gCollHitVertex->y;
                base += D_8012C1F8;
                mode = gCollHitFace->index;
                if (gObjLastAlloc != 0) {
                    mode >>= 16;
                    mode = gCollNormalsOffset + mode * 4;
                    normal += mode;
                    p = gCollNormalOut;
                    out = gCollPointOut;
                    cam = gXformVertsPtr;
                    mode = shape->flags;
                    if (mode & 1) {
                        nx = normal[3] * 0.0078125f;
                        p[0] = nx;
                        nx = normal[1] * 0.0078125f;
                        p++;
                        p[0] = nx;
                        dx = cam[0];
                        dz = cam[1];
                        dx += gCollProbeX;
                        dz += gCollProbeZ;
                        out[0] = dx;
                        out[1] = base;
                        out[2] = dz;
                        dx = cam[0];
                        dz = cam[1];
                    } else {
                        nx = normal[3] * 0.0078125f;
                        ny = normal[2] * 0.0078125f;
                        dx = gCollShapeCos;
                        x = dx * nx;
                        dz = gCollShapeSin;
                        nx *= dz;
                        p[1] = ny;
                        pz = normal[1] * 0.0078125f;
                        z = dz * pz;
                        pz *= dx;
                        z += x;
                        pz -= nx;
                        p++;
                        p[-1] = z;
                        p[1] = pz;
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
                        out[1] = base;
                        out[2] = dz;
                        dz -= gCollProbeZ;
                    }
                    c = FloatRecipSafe(p[0]);
                    pz = dx * p[-1];
                    x = dz * p[1];
                    x += pz;
                    nx = c * x;
                    return nx + base;
                }
            }
        }
    }
    return 1.1754942e-38f;
}
