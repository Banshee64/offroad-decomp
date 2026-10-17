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

extern float D_8012C1F4[3];
extern float D_8012C1F8;
extern s32 D_800949FC;
extern s32 D_8012C334;
extern float *D_8012C340;
extern float *D_80096990;
extern float *D_8007F87C;
extern Surface *D_80096364;
extern Level *D_80096A80;
extern float D_800D5414;
extern float D_801001B4;
extern float D_8010337C;
extern float D_80097158;
extern float func_8004239C(s32, float *);
extern void func_80040404(float *);
extern float func_80042A30(float);

/* Ground height variant of func_8003E9DC that also writes the world-space
   hit point to D_8012C340. Bit 0 of `mode` selects local coordinates and the
   sign bit forces a miss. Retail adds the surface offset to `normal` without
   ever initialising it (the table base D_8015E5CC is never loaded here); the
   C keeps that so the code matches. */
float func_8003FA8C(float x, float z, Shape *shape, s32 d, s32 e, s32 mode)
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

    D_8010337C = x;
    D_80097158 = z;
    if (mode & 1) {
        x = shape->x - x;
        p = shape->bounds;
        z = shape->z - z;
    } else {
        p = shape->bounds;
        nx = func_8004239C(shape->angle, &D_800D5414);
        x = D_8010337C;
        x -= shape->x;
        base = D_800D5414;
        z = D_80097158;
        z -= shape->z;
        pz = nx * x;
        x *= base;
        c = nx * z;
        z *= base;
        x = c - x;
        z += pz;
        D_801001B4 = nx;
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
            D_8012C1F4[0] = x;
            D_8012C1F8 = ny;
            if (outside == 0) {
                D_8012C1F4[2] = z;
                mode = ((s32 *)p)[7];
                mode++;
                D_800949FC = mode * 12;
                func_80040404(p);
                base = D_80096A80->y;
                base += D_8012C1F8;
                mode = D_80096364->index;
                if (D_8012C334 != 0) {
                    mode >>= 16;
                    mode = D_800949FC + mode * 4;
                    normal += mode;
                    p = D_80096990;
                    out = D_8012C340;
                    cam = D_8007F87C;
                    mode = shape->flags;
                    if (mode & 1) {
                        nx = normal[3] * 0.0078125f;
                        p[0] = nx;
                        nx = normal[1] * 0.0078125f;
                        p++;
                        p[0] = nx;
                        dx = cam[0];
                        dz = cam[1];
                        dx += D_8010337C;
                        dz += D_80097158;
                        out[0] = dx;
                        out[1] = base;
                        out[2] = dz;
                        dx = cam[0];
                        dz = cam[1];
                    } else {
                        nx = normal[3] * 0.0078125f;
                        ny = normal[2] * 0.0078125f;
                        dx = D_800D5414;
                        x = dx * nx;
                        dz = D_801001B4;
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
                        nx -= D_8012C1F4[0];
                        ny = cam[1];
                        ny -= D_8012C1F4[2];
                        x = dx * nx;
                        z = dz * ny;
                        ny *= dx;
                        dz *= nx;
                        dx = x + z;
                        dz = ny - dz;
                        dx += shape->x;
                        dz += shape->z;
                        out[0] = dx;
                        dx -= D_8010337C;
                        out[1] = base;
                        out[2] = dz;
                        dz -= D_80097158;
                    }
                    c = func_80042A30(p[0]);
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
