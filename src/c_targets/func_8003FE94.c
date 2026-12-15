/* kmc-flags: -g */
/* Twin of CollObjMeshHeight with a front part that rotates the probe into the
 * body frame. Matched in pass 57 (2026-12-08).
 * Forms with retail evidence:
 * - `n = gCollHitFace->normal; n >>= 16;`: the field is a word whose top half
 *   is the normal index, as in matched 8003FA8C and 8003E9DC, where retail keeps the
 *   shift. Here combine folds both into retail's lh. The shift's references
 *   give n priority over p (s1/s2).
 * - Each arm of the call chain loads m, base and dz itself; jump2 merges the
 *   copies and keeps retail's load order.
 * - gCollFaceCache shares `outside`; pz also holds the first rotation product.
 * - The surface pointer is the matrix walker plus the cell offset. On the
 *   flags-bit-0 path it is never initialised in retail (original bug). */
#include "offroad_collision.h"
#include "offroad_draw.h"
#include "offroad_object.h"

extern float gCollLocalProbe[3];
extern float gCollItemBaseY;
extern s32 gCollNormalsOffset;
extern CollFace *gCollHitFace;
extern float gCollProbeX;
extern float gCollProbeZ;
extern float FloatRecipSafe(float);

/* Sibling of CollObjMeshHeight for bodies flagged 8 (see CollObjContactHeight). */
float CollObjHeightYaw(float x, float z, SceneObject *body, float *key, float *pointOut, s32 flags)
{
    s32 outside;
    s32 n;
    float *level;
    float *m;
    float *mtx;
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

    outside = (s32)gCollFaceCache;
    gCollProbeX = x;
    gCollProbeZ = z;
    n = flags;
    if (n & 1) {
        x = body->pos.x - x;
        z = body->pos.z - z;
        p = (float *)body->model;
    } else {
        outside |= body->angle[2];
        n = body->angle[0];
        level = gScratchMtx->m[0];
        if (flags & 0x10) {
            MtxSetRotY(body->angle[1], level);
            m = gScratchMtx->m[0];
            base = gCollProbeX;
            dz = gCollProbeZ;
        } else if (outside != 0) {
            MtxEuler(body->angle, (float (*)[4])level); /* level points at gScratchMtx rows here */
            m = gScratchMtx->m[0];
            base = gCollProbeX;
            dz = gCollProbeZ;
        } else {
            MtxSetRotY(body->angle[1], level);
            m = gScratchMtx->m[0];
            base = gCollProbeX;
            dz = gCollProbeZ;
        }
        base = body->pos.x - base;
        dz = body->pos.z - dz;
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
        p = (float *)body->model;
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
            b = body->pos.y;
            gCollLocalProbe[0] = x;
            gCollItemBaseY = b;
            if (outside == 0) {
                gCollLocalProbe[2] = z;
                n = ((s32 *)p)[7];
                n++;
                gCollNormalsOffset = n * 12;
                CollFindFace28Cached((SceneModel *)p); /* p holds the body model here */
                n = gCollHitFace->normal;
                n >>= 16;
                level = &gCollHitVertex->x;
                n = gCollNormalsOffset + n * 4;
                if (gObjLastAlloc != 0) {
                    m = (float *)((s8 *)m + n);
                    n = body->flags;
                    p = gCollNormalOut;
                    out = gCollPointOut;
                    cam = &gXformVertsPtr->x;
                    if (n & 1) {
                        base = level[1];
                        pz = ((s8 *)m)[2] * 0.0078125f;
                        base += gCollItemBaseY;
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
                        mtx = gScratchMtx->m[0];
                        a = z * *mtx++;
                        b = dx * *mtx++;
                        *p = a;
                        a = base * *mtx;
                        mtx += 2;
                        x = b + *p;
                        *p = a;
                        a = z * *mtx++;
                        b = dx * *mtx++;
                        x += *p;
                        *p = x;
                        x = base * *mtx;
                        p++;
                        mtx += 2;
                        z *= *mtx++;
                        *p = a;
                        a = dx * *mtx;
                        x += *p;
                        *p = x;
                        x = base * mtx[1];
                        p[1] = a;
                        x += a;
                        b += *p;
                        x += z;
                        p[1] = x;
                        *p = b;
                        z = cam[0];
                        dx = level[1];
                        level = gScratchMtx->m[0];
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
                        base += body->pos.y;
                        dz += z;
                        dx = *(out - 1);
                        *out = base;
                        dz += body->pos.z;
                        dx += body->pos.x;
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
