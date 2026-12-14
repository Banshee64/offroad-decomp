/* kmc-flags: -g */
#include "offroad_collision.h"

typedef signed char s8;

extern float gCollLocalProbe[3];
extern float gCollItemBaseY;
extern s32 gCollNormalsOffset;
extern s32 gObjLastAlloc;
extern float *gCollPointOut;
extern float *gCollNormalOut;
extern float *gXformVertsPtr;
extern CollFace *gCollHitFace;
extern RacerVec3 *gCollHitVertex;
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
float CollItemHeightYaw(float x, float z, TrackItem *shape, s32 unusedNormalOut, s32 unusedPointOut, s32 mode)
{
    s32 outside;
    s8 *normal;
    float *p;
    float *xformVert;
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
        x = shape->pos.x - x;
        p = (float *)shape->model;
        z = shape->pos.z - z;
    } else {
        p = (float *)shape->model;
        nx = AngleSinCosLerp(shape->yaw, &gCollShapeCos);
        x = gCollProbeX;
        x -= shape->pos.x;
        base = gCollShapeCos;
        z = gCollProbeZ;
        z -= shape->pos.z;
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
            ny = shape->pos.y;
            gCollLocalProbe[0] = x;
            gCollItemBaseY = ny;
            if (outside == 0) {
                gCollLocalProbe[2] = z;
                mode = ((s32 *)p)[7];
                mode++;
                gCollNormalsOffset = mode * 12;
                CollFindFace28Cached(p);
                base = gCollHitVertex->y;
                base += gCollItemBaseY;
                mode = gCollHitFace->normal;
                if (gObjLastAlloc != 0) {
                    mode >>= 16;
                    mode = gCollNormalsOffset + mode * 4;
                    normal += mode;
                    p = gCollNormalOut;
                    out = gCollPointOut;
                    xformVert = gXformVertsPtr;
                    mode = shape->flags;
                    if (mode & 1) {
                        nx = normal[3] * 0.0078125f;
                        p[0] = nx;
                        nx = normal[1] * 0.0078125f;
                        p++;
                        p[0] = nx;
                        dx = xformVert[0];
                        dz = xformVert[1];
                        dx += gCollProbeX;
                        dz += gCollProbeZ;
                        out[0] = dx;
                        out[1] = base;
                        out[2] = dz;
                        dx = xformVert[0];
                        dz = xformVert[1];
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
