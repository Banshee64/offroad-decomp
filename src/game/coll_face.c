/* Collision face lookup (0x8003F5CC-0x800408D0).
 * The end of the object 0x8003D0A0-0x800408D0; see collision.c. */
/* module: 0x8003F5CC 0x800408D0 */
/* kmc-flags: -g */
#include "offroad_collision.h"
#include "offroad_draw.h"
#include "offroad_track.h"
#include "offroad_object.h"
#include "offroad_scene.h"
#include "offroad_dma_matching.h"

extern float gCollLocalProbe[3];
extern float gCollItemBaseY;
extern s32 gCollNormalsOffset;
extern CollFace *gCollHitFace;
extern float gCollProbeX;
extern float gCollProbeZ;
extern float FloatRecipSafe(float);
extern float gCollShapeCos;
extern float gCollShapeSin;

/* Model-surface variant of CollShapeHeightLocal for bodies with flag 1: (x, z) is
   the probe relative to the body. Rejects points outside the bounds
   p[1..6], selects the surface normal into gCollNormalOut and the probe point
   into gCollPointOut, rotating both by the 3x4 matrix gScratchMtx (and moving
   the point to the body) unless the shape is axis-aligned (flags bit 0),
   and returns the plane height, or 1.1754942e-38f (FLT_MIN) on a miss.
   As in CollShapeHeightLocal the retail source reuses a few float temporaries
   (and the level pointer as the matrix walker); the partial products are
   stored to the output rows and reloaded once their temporary is reused. */
float CollObjMeshHeight(float x, float z, SceneObject *unusedBody, float *unusedNormalOut, float *unusedPointOut, SceneObject *body, float *p)
{
    s32 outside;
    s32 n;
    s32 hit;
    float *level;
    s8 *normal;
    float *xformVert;
    float *out;
    float base;
    float invNy;
    float pz;
    float dx;
    float dz;
    float xlo;
    float a, b;
    float *mtx;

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
            b = body->pos.y;
            gCollLocalProbe[0] = x;
            gCollItemBaseY = b;
            if (outside == 0) {
                gCollLocalProbe[2] = z;
                n = ((s32 *)p)[7];
                n++;
                gCollNormalsOffset = n * 12;
                hit = CollFindFace24Cached((SceneModel *)p); /* p holds the model here */
                n = COLL_FACE_NORMAL(gCollHitFace);
                level = &gCollHitVertex->x;
                normal = (s8 *)gStepSection; /* CollPointInFace left the vertex base here */
                n = gCollNormalsOffset + n * 4;
                if (hit != 0) {
                    normal += n;
                    n = body->flags;
                    p = gCollNormalOut;
                    out = gCollPointOut;
                    xformVert = &gXformVertsPtr->x;
                    if (n & 1) {
                        base = level[1];
                        b = normal[2] * 0.0078125f;
                        base += gCollItemBaseY;
                        a = normal[3] * 0.0078125f;
                        p[0] = a;
                        a = normal[1] * 0.0078125f;
                        p++;
                        p[0] = b;
                        p[1] = a;
                        dx = xformVert[0];
                        dx += gCollProbeX;
                        dz = xformVert[1];
                        dz += gCollProbeZ;
                        out[1] = base;
                        out[0] = dx;
                        out[2] = dz;
                        dx = xformVert[0];
                        dz = xformVert[1];
                    } else {
                        z = normal[3] * 0.0078125f;
                        dx = normal[2] * 0.0078125f;
                        base = normal[1] * 0.0078125f;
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
                        z = xformVert[0];
                        dx = level[1];
                        level = gScratchMtx->m[0];
                        z -= gCollLocalProbe[0];
                        a = z * *level++;
                        b = dx * *level++;
                        base = xformVert[1];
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
                    invNy = FloatRecipSafe(p[0]);
                    b = dx * p[-1];
                    x = dz * p[1];
                    x += b;
                    a = invNy * x;
                    return a + base;
                }
            }
        }
    }
    return 1.1754942e-38f;
}

/* Set the collision outputs and run CollItemHeightYaw on the track item with
 * its flags word. x and z pass through as raw float bits. */
float CollItemHeightYawEntry(float x, float z, TrackItem *item, float *normalOut, float *pointOut)
{
    s32 flags = item->flags;

    gCollNormalOut = normalOut;
    gCollPointOut = pointOut;
    return CollItemHeightYaw(x, z, item, normalOut, pointOut, flags);
}

/* Ground height variant of CollShapeHeightMesh that also writes the world-space
   hit point to gCollPointOut. Bit 0 of `mode` selects local coordinates and the
   sign bit forces a miss. Retail adds the surface offset to `normal` without
   ever initialising it (the table base gStepSection is never loaded here); the
   C keeps that so the code matches. */
float CollItemHeightYaw(float x, float z, TrackItem *shape, float *unusedNormalOut, float *unusedPointOut, s32 mode)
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
                CollFindFace28Cached((SceneModel *)p); /* p holds the shape model here */
                base = gCollHitVertex->y;
                base += gCollItemBaseY;
                mode = gCollHitFace->normal;
                if (gObjLastAlloc != 0) {
                    mode >>= 16;
                    mode = gCollNormalsOffset + mode * 4;
                    normal += mode;
                    p = gCollNormalOut;
                    out = gCollPointOut;
                    xformVert = &gXformVertsPtr->x;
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

/* Object version of CollItemHeightYawEntry: set the collision outputs and
 * run CollObjHeightYaw with the object's flags word. x and z pass
 * through as raw float bits. */
float CollObjHeightYawEntry(float x, float z, SceneObject *object, float *normalOut, float *pointOut)
{
    s32 flags = object->flags;

    gCollNormalOut = normalOut;
    gCollPointOut = pointOut;
    return CollObjHeightYaw(x, z, object, normalOut, pointOut, flags);
}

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

/* Find the face under the probe in model with 28-byte faces, trying the
 * cached face offsets first. */
s32 CollFindFace28Cached(SceneModel *model)
{
    u32 cacheCount = gCollFaceCacheCount;
    gCollFaceStride = 28;
    return CollFindFaceCached(model, cacheCount);
}

/* Find the face under the probe in model with 24-byte faces, trying the
 * cached face offsets first. */
s32 CollFindFace24Cached(SceneModel *model)
{
    u32 cacheCount = gCollFaceCacheCount;
    gCollFaceStride = 24;
    return CollFindFaceCached(model, cacheCount);
}

/* Configure the scan stride used by the shared context-processing helper. */
s32 CollFindFace28(SceneModel *model) {
    gCollFaceStride = 0x1C;
    return CollFindFace(model);
}

/* Alternate scan stride for the shared context-processing helper. */
s32 CollFindFace24(SceneModel *model) {
    gCollFaceStride = 0x18;
    return CollFindFace(model);
}

/* Search the model's faces (0..lastFace) for the point; record the winning face offset. */
s32 CollFindFace(SceneModel *model)
{
    s32 remaining = model->lastFace;
    u8 *base = model->faces;
    u32 offset = 0;
    do {
        if (CollPointInFace((CollFace *)(base + offset), model->verts, -1.0f) == 1) {
            gCollHitFaceOffset = offset;
            return 1;
        }
        offset += gCollFaceStride;
    } while (--remaining >= 0);
    return 0;
}

/* Try cached face offsets first, then every face of the model from the
   captured base. `words` is retail's second copy of the model pointer
   (move s6,s3 at entry, lw 40(s6) after the cache loop). */

s32 CollFindFaceCached(SceneModel *model, s32 count)
{
    SceneModel *words;
    u32 offset, i, remaining;
    u8 *base;

    words = model;
    base = model->faces;
    if (count > 0) {
        remaining = count - 1;
        i = 0;
        do {
            offset = gCollFaceCache[i];
            if ((s32)offset >= 0 && CollPointInFace((CollFace *)((u8 *)model->faces + offset), model->verts, 0.0f) == 1) goto found;
            remaining--;
            i++;
        } while ((s32)remaining >= 0);
    }
    remaining = words->lastFace;
    offset = 0;
    do {
        if (CollPointInFace((CollFace *)(base + offset), model->verts, 1.0f) == 1) goto found;
        offset += gCollFaceStride;
    } while ((s32)--remaining >= 0);
    return 0;
found: /* shared tail of both searches */
    gCollHitFaceOffset = offset;
    return 1;
}

/* Return whether the query point (-gCollLocalProbe[0], -gCollLocalProbe[2]) lies
   inside the face's triangle or quad in the X/Z plane (even-odd rule).
   With a nonzero `facing`, faces whose normal Y points the other way are
   rejected. On a hit the face's corners are copied to gXformVertsPtr and the
   face is remembered. The normal address is built in two steps, as retail
   adds gCollNormalsOffset to the vertex base before the normal offset. */
s32 CollPointInFace(CollFace *face, float *points, float facing)
{
    s32 idx[4];
    s32 n;
    s32 i;
    s32 j;
    s32 inside;
    float qx;
    float qz;
    float cz;
    float pz;
    float *out;
    float ny;
    s8 *nrm;

    nrm = (s8 *)points + gCollNormalsOffset;
    nrm += COLL_FACE_NORMAL(face) * 4;
    ny = nrm[2] * 0.0078125f;
    if (facing != 0.0f && ny * facing <= 0.0f) {
        return 0;
    }
    idx[1] = FACE_HI(face->vert[0]);
    idx[0] = FACE_LO(face->vert[0]);
    idx[3] = FACE_HI(face->vert[1]);
    idx[2] = FACE_LO(face->vert[1]);
    n = 4;
    qx = -gCollLocalProbe[0];
    qz = -gCollLocalProbe[2];
    if (idx[2] == idx[3]) {
        n = 3;
    }
    inside = 0;
    for (i = 0, j = n - 1; i < n; j = i++) {
        cz = points[idx[i] + 2];
        pz = points[idx[j] + 2];
        if (((cz <= qz) & (qz < pz)) || ((pz <= qz) & (qz < cz))) {
            if (qx - points[idx[i]]
                < (points[idx[j]] - points[idx[i]]) * (qz - cz) / (pz - cz)) {
                inside = !inside;
            }
        }
    }
    if (inside == 1) {
        out = &gXformVertsPtr->x;
        for (i = 0; i < n; i++) {
            out[i * 2] = gCollLocalProbe[0] + points[idx[i]];
            out[i * 2 + 1] = gCollLocalProbe[2] + points[idx[i] + 2];
        }
        gCollHitFace = face;
        gStepSection = (TrackSection *)points; /* the step-section word doubles as the hit model's vertex base */
        gCollHitVertex = (RacerVec3 *)(points + idx[0]); /* the face's first corner */
    }
    return inside;
}
