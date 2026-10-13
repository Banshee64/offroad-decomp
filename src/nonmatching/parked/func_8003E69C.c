/* kmc-flags: -g */
/* NONMATCHING: penalty 2025 (from m2c 6885). Control flow, loads and stores
   match; the rest is FP register allocation. Retail keeps cos/sin in
   f22/f20 (later dx/dz) and uses fresh temporaries (f4/f6/f12/f14). */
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
    u8 unk0[0xC];
    s16 index;
} Surface;

typedef struct {
    s32 unk0;
    float y;
} Level;

extern float D_8012C1F4[3];
extern float D_8012C1F8;
extern s32 D_800949FC;
extern float *D_80096990;
extern float *D_8007F87C;
extern Surface *D_80096364;
extern Level *D_80096A80;
extern s8 *D_8015E5CC;
extern float D_800D5414;
extern float D_801001B4;
extern float D_8010337C;
extern float D_80097158;
extern s32 func_80040498(float *);
extern float func_80042A30(float);

float func_8003E69C(float x, float z, s32 *record, s32 d, Shape *shape, float *p)
{
    s32 outside;
    s8 *normal;
    float base;
    float *cam;
    float zlo;
    float xlo;
    float xhi;
    float zhi;
    float nx;
    float nz;
    float slope;
    float ny;
    float c;
    float s;
    float px;
    float pz;
    float dx;
    float dz;

    outside = 0;
    xlo = p[1] + x;
    zlo = p[3] + z;
    if (!(xlo > 0.0f)) {
        xhi = p[4] + x;
        if (xhi < 0.0f) {
            outside = 1;
        }
        zhi = p[6] + z;
        if (!(zlo > 0.0f)) {
            if (zhi < 0.0f) {
                outside = 1;
            }
            D_8012C1F4[0] = x;
            D_8012C1F8 = shape->y;
            if (outside == 0) {
                D_8012C1F4[2] = z;
                D_800949FC = (((s32 *)p)[7] + 1) * 12;
                if (func_80040498(p) != 0) {
                    normal = D_8015E5CC + D_80096364->index * 4 + D_800949FC;
                    base = D_80096A80->y + D_8012C1F8;
                    p = D_80096990;
                    cam = D_8007F87C;
                    if (shape->flags & 1) {
                        nx = normal[3] * 0.0078125f;
                        ny = normal[2] * 0.0078125f;
                        p[0] = nx;
                        nz = normal[1] * 0.0078125f;
                        p++;
                        p[0] = ny;
                        p[1] = nz;
                        dx = cam[0];
                        dz = cam[1];
                    } else {
                        nx = normal[3] * 0.0078125f;
                        ny = normal[2] * 0.0078125f;
                        c = D_800D5414;
                        s = D_801001B4;
                        p++;
                        p[0] = ny;
                        nz = normal[1] * 0.0078125f;
                        p[-1] = s * nz + c * nx;
                        p[1] = nz * c - nx * s;
                        px = cam[0] - D_8012C1F4[0];
                        pz = cam[1] - D_8012C1F4[2];
                        dx = c * px + s * pz + shape->x;
                        dz = pz * c - s * px + shape->z;
                        dx -= D_8010337C;
                        dz -= D_80097158;
                    }
                    slope = func_80042A30(p[0]);
                    px = p[-1] * dx;
                    pz = p[1] * dz;
                    pz += px;
                    return slope * pz + base;
                }
            }
        }
    }
    return 1.1754942e-38f;
}
