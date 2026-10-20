/* kmc-flags: -g */
#include "offroad_types.h"

typedef signed char s8;

typedef struct {
    u8 unk0[0x14];
    u32 flags;
    u8 unk18[0x30 - 0x18];
    float x;
    float y;
    float z;
} Body;

typedef struct {
    u8 unk0[0xC];
    s16 index;
} Surface;

extern float D_8012C1F4[3];
extern float D_8012C1F8;
extern s32 D_800949FC;
extern float *D_80096990;
extern float *D_8012C340;
extern float *D_8007F87C;
extern float *D_8007F8A8;
extern Surface *D_80096364;
extern float *D_80096A80;
extern s8 *D_8015E5CC;
extern float D_8010337C;
extern float D_80097158;
extern s32 func_80040438(float *);
extern float func_80042A30(float);

/* Model-surface variant of func_8003E69C for bodies with flag 1: (x, z) is
   the probe relative to the body. Rejects points outside the bounds
   p[1..6], selects the surface normal into D_80096990 and the probe point
   into D_8012C340, rotating both by the 3x4 matrix D_8007F8A8 (and moving
   the point to the body) unless the shape is axis-aligned (flags bit 0),
   and returns the plane height, or 1.1754942e-38f (FLT_MIN) on a miss.
   As in func_8003E69C the retail source reuses a few float temporaries
   (and the level pointer as the matrix walker); the partial products are
   stored to the output rows and reloaded once their temporary is reused. */
float func_8003F5CC(float x, float z, s32 *record, s32 d, s32 e, Body *body, float *p)
{
    s32 outside;
    s32 n;
    s32 hit;
    float *level;
    s8 *normal;
    float *cam;
    float *out;
    float base;
    float c;
    float pz;
    float dx;
    float dz;
    float xlo;
    float a, b;
    float *m;

    outside = 0;
    xlo = x + p[1];
    pz = z + p[3];
    if (!(xlo > 0.0f)) {
        a = x + p[4];
        if (a < 0.0f) {
            outside = 1;
        }
        a = z + p[6];
        if (!(pz > 0.0f)) {
            if (a < 0.0f) {
                outside = 1;
            }
            b = body->y;
            D_8012C1F4[0] = x;
            D_8012C1F8 = b;
            if (outside == 0) {
                D_8012C1F4[2] = z;
                n = ((s32 *)p)[7];
                n++;
                D_800949FC = n * 12;
                hit = func_80040438(p);
                n = D_80096364->index;
                level = D_80096A80;
                normal = D_8015E5CC;
                n = D_800949FC + n * 4;
                if (hit != 0) {
                    normal += n;
                    n = body->flags;
                    p = D_80096990;
                    out = D_8012C340;
                    cam = D_8007F87C;
                    if (n & 1) {
                        base = level[1];
                        b = normal[2] * 0.0078125f;
                        base += D_8012C1F8;
                        a = normal[3] * 0.0078125f;
                        p[0] = a;
                        a = normal[1] * 0.0078125f;
                        p++;
                        p[0] = b;
                        p[1] = a;
                        dx = cam[0];
                        dx += D_8010337C;
                        dz = cam[1];
                        dz += D_80097158;
                        out[1] = base;
                        out[0] = dx;
                        out[2] = dz;
                        dx = cam[0];
                        dz = cam[1];
                    } else {
                        z = normal[3] * 0.0078125f;
                        dx = normal[2] * 0.0078125f;
                        base = normal[1] * 0.0078125f;
                        m = D_8007F8A8;
                        a = z * *m++;
                        b = dx * *m++;
                        *p = a;
                        a = base * *m;
                        m += 2;
                        x = b + *p;
                        *p = a;
                        a = z * *m++;
                        b = dx * *m++;
                        x += *p;
                        *p = x;
                        x = base * *m;
                        p++;
                        m += 2;
                        z *= *m++;
                        *p = a;
                        a = dx * *m;
                        x += *p;
                        *p = x;
                        x = base * m[1];
                        p[1] = a;
                        x += a;
                        b += *p;
                        x += z;
                        p[1] = x;
                        *p = b;
                        z = cam[0];
                        dx = level[1];
                        level = D_8007F8A8;
                        z -= D_8012C1F4[0];
                        a = z * *level++;
                        b = dx * *level++;
                        base = cam[1];
                        base -= D_8012C1F4[2];
                        *out = a;
                        a = base * *level;
                        level += 2;
                        x = b + *out;
                        *out = a;
                        a = z * *level++;
                        x += *out;
                        b = dx * *level++;
                        *out = x;
                        x = base * *level;
                        level += 2;
                        out++;
                        z *= *level++;
                        *out = a;
                        a = dx * *level;
                        x += *out;
                        *out = x;
                        x = base * level[1];
                        dz = x + a;
                        base = b + *out;
                        out[1] = a;
                        base += body->y;
                        dz += z;
                        dx = *(out - 1);
                        *out = base;
                        dz += body->z;
                        dx += body->x;
                        *(out - 1) = dx;
                        out[1] = dz;
                        dx -= D_8010337C;
                        dz -= D_80097158;
                    }
                    c = func_80042A30(p[0]);
                    b = dx * p[-1];
                    x = dz * p[1];
                    x += b;
                    a = c * x;
                    return a + base;
                }
            }
        }
    }
    return 1.1754942e-38f;
}
