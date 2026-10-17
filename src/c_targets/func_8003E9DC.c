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
extern float *D_80096990;
extern float *D_8007F87C;
extern Surface *D_80096364;
extern Level *D_80096A80;
extern s8 *D_8015E5CC;
extern float D_800D5414;
extern float D_801001B4;
extern float D_8010337C;
extern float D_80097158;
extern float func_8004239C(s32, float *);
extern void func_8004046C(float *, s32);
extern float func_80042A30(float);

/* Ground height under (x, z) for a shape: like func_8003E69C, but takes
   world coordinates and, unless `local` is set, first rotates them into the
   shape's frame with func_8004239C (cos returned, sin to D_800D5414), and
   calls func_8004046C to select the surface (hit flag in D_8012C334). */
float func_8003E9DC(float x, float z, Shape *shape, s32 d, s32 local)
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

    D_8010337C = x;
    D_80097158 = z;
    if (local) {
        x -= shape->x;
        p = shape->bounds;
        z -= shape->z;
    } else {
        p = shape->bounds;
        nx = func_8004239C(shape->angle, &D_800D5414);
        x = D_8010337C;
        x -= shape->x;
        base = D_800D5414;
        z = D_80097158;
        z -= shape->z;
        ny = nx * x;
        x *= base;
        c = nx * z;
        z *= base;
        x = c - x;
        z += ny;
        D_801001B4 = nx;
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
            D_8012C1F4[0] = x;
            D_8012C1F8 = ny;
            if (outside == 0) {
                D_8012C1F4[2] = z;
                n = ((s32 *)p)[7];
                n++;
                D_800949FC = n * 12;
                func_8004046C(p, n);
                normal = D_8015E5CC;
                base = D_80096A80->y;
                base += D_8012C1F8;
                n = D_80096364->index;
                if (D_8012C334 != 0) {
                    normal += (n >> 16) * 4;
                    normal += D_800949FC;
                    n = shape->flags;
                    p = D_80096990;
                    cam = D_8007F87C;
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
                        dx = D_800D5414;
                        x = dx * nx;
                        dz = D_801001B4;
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
                        nx -= D_8012C1F4[0];
                        pz = cam[1];
                        pz -= D_8012C1F4[2];
                        x = dx * nx;
                        z = dz * pz;
                        pz *= dx;
                        dz *= nx;
                        dx = x + z;
                        dz = pz - dz;
                        dx += shape->x;
                        dz += shape->z;
                        dx -= D_8010337C;
                        dz -= D_80097158;
                    }
                    c = func_80042A30(p[0]);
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
