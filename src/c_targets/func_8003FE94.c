/* kmc-flags: -g */
/* Twin of CollObjMeshHeight with a front part that rotates the probe into the
 * body frame. Matched in pass 57 (2026-12-08).
 * Forms with retail evidence:
 * - `n = gCollHitFace->index; n >>= 16;`: the field is a word whose top half
 *   is the index, as in matched 8003FA8C and 8003E9DC, where retail keeps the
 *   shift. Here combine folds both into retail's lh. The shift's references
 *   give n priority over p (s1/s2).
 * - Each arm of the call chain loads m, base and dz itself; jump2 merges the
 *   copies and keeps retail's load order.
 * - gCollFaceCache shares `outside`; pz also holds the first rotation product.
 * - The surface pointer is the matrix walker plus the cell offset. On the
 *   flags-bit-0 path it is never initialised in retail (original bug). */
#include "offroad_types.h"

typedef signed char s8;

typedef struct {
    u8 unk0[0x14];
    u32 flags;
    u8 unk18[0x30 - 0x18];
    float x;
    float y;
    float z;
    s32 angles[1];
    s32 unk40;
    s32 unk44;
    u8 unk48[0x54 - 0x48];
    float *bounds;
} Body;

typedef struct {
    u8 unk0[0xC];
    s32 index;
} Surface;

extern float gCollLocalProbe[3];
extern float D_8012C1F8;
extern s32 gCollNormalsOffset;
extern s32 gCollFaceCache;
extern s32 gObjLastAlloc;
extern float *gCollNormalOut;
extern float *gCollPointOut;
extern float *gXformVertsPtr;
extern float *gScratchMtx;
extern Surface *gCollHitFace;
extern float *gCollHitVertex;
extern float gCollProbeX;
extern float gCollProbeZ;
extern void MtxEuler(s32 *, float *);
extern void MtxSetRotY(s32);
extern void CollFindFace28Cached(float *);
extern float FloatRecipSafe(float);

/* Sibling of CollObjMeshHeight for bodies flagged 8 (see CollObjContactHeight). */
float CollObjHeightYaw(float x, float z, Body *body, s32 key, s32 arg4, s32 flags)
{
    s32 outside;
    s32 n;
    float *level;
    float *m;
    float *r;
    float *cam;
    float *out;
    float *p;
    float base;
    float c;
    float pz;
    float bz;
    float dx;
    float dz;
    float xlo;
    float a, b;

    outside = gCollFaceCache;
    gCollProbeX = x;
    gCollProbeZ = z;
    n = flags;
    if (n & 1) {
        x = body->x - x;
        z = body->z - z;
        p = body->bounds;
    } else {
        outside |= body->unk44;
        n = body->angles[0];
        level = gScratchMtx;
        if (flags & 0x10) {
            MtxSetRotY(body->unk40);
            m = gScratchMtx;
            base = gCollProbeX;
            dz = gCollProbeZ;
        } else if (outside != 0) {
            MtxEuler(body->angles, level);
            m = gScratchMtx;
            base = gCollProbeX;
            dz = gCollProbeZ;
        } else {
            MtxSetRotY(body->unk40);
            m = gScratchMtx;
            base = gCollProbeX;
            dz = gCollProbeZ;
        }
        base = body->x - base;
        dz = body->z - dz;
        c = FloatRecipSafe(m[5]);
        pz = base * m[1];
        dx = dz * m[9];
        a = base * m[0];
        m += 4;
        dx += pz;
        pz = dz * m[4];
        dx *= c;
        x = dx * *m++;
        z = dx * m[1];
        m++;
        pz += a;
        a = base * m[-4];
        x += pz;
        pz = dz * m[4];
        pz += a;
        z += pz;
        p = body->bounds;
    }
    outside = 0;
    xlo = p[1] + x;
    bz = p[3] + z;
    if (!(xlo > 0.0f)) {
        a = p[4] + x;
        if (a < 0.0f) {
            outside = 1;
        }
        if (!(bz > 0.0f)) {
            if (n < 0) {
                outside = 1;
            }
            b = body->y;
            gCollLocalProbe[0] = x;
            D_8012C1F8 = b;
            if (outside == 0) {
                gCollLocalProbe[2] = z;
                n = ((s32 *)p)[7];
                n++;
                gCollNormalsOffset = n * 12;
                CollFindFace28Cached(p);
                n = gCollHitFace->index;
                n >>= 16;
                level = gCollHitVertex;
                n = gCollNormalsOffset + n * 4;
                if (gObjLastAlloc != 0) {
                    m = (float *)((s8 *)m + n);
                    n = body->flags;
                    p = gCollNormalOut;
                    out = gCollPointOut;
                    cam = gXformVertsPtr;
                    if (n & 1) {
                        base = level[1];
                        pz = ((s8 *)m)[2] * 0.0078125f;
                        base += D_8012C1F8;
                        c = ((s8 *)m)[3] * 0.0078125f;
                        p[0] = c;
                        c = ((s8 *)m)[1] * 0.0078125f;
                        p++;
                        p[0] = pz;
                        p[1] = c;
                        dx = cam[0];
                        dx += gCollProbeX;
                        dz = cam[1];
                        dz += gCollProbeZ;
                        out[1] = base;
                        out[0] = dx;
                        out[2] = dz;
                        dx = cam[0];
                        dz = cam[1];
                    } else {
                        z = m[0];
                        dx = m[1];
                        base = m[2];
                        r = gScratchMtx;
                        a = z * *r++;
                        b = dx * *r++;
                        *p = a;
                        a = base * *r;
                        r += 2;
                        x = b + *p;
                        *p = a;
                        a = z * *r++;
                        b = dx * *r++;
                        x += *p;
                        *p = x;
                        x = base * *r;
                        p++;
                        r += 2;
                        z *= *r++;
                        *p = a;
                        a = dx * *r;
                        x += *p;
                        *p = x;
                        x = base * r[1];
                        p[1] = a;
                        x += a;
                        b += *p;
                        x += z;
                        p[1] = x;
                        *p = b;
                        z = cam[0];
                        dx = level[1];
                        level = gScratchMtx;
                        z -= gCollLocalProbe[0];
                        a = z * *level++;
                        b = dx * *level++;
                        base = cam[1];
                        base -= gCollLocalProbe[2];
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
                        dx -= gCollProbeX;
                        dz -= gCollProbeZ;
                    }
                    c = FloatRecipSafe(p[0]);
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
