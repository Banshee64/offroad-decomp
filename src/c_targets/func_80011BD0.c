/* Object render loop (5,056 bytes): depth key, distance fade, screen
 * culling, level of detail, model matrix, vertex transform and the face
 * renderers, with a 27-entry part sort. Matching notes:
 * - `depth = y; }` closes the far arm on one line: a separate `}` line
 *   puts a -g line label between the mfc1 and the join label, so gas
 *   emits the mfc1 hazard nop before the join and the near arm's j skips
 *   it; retail's j lands on the nop.
 * - The object loop and the outer sort loop are written with labels, so
 *   loop.c does not see them (retail hoists nothing out of either).
 * - One counter `i` serves every loop (transform, common call, faces,
 *   27-entry transform, sort inner, final draw loop). Because it is also
 *   the final loop's counter it outlives k, so CSE keeps i (not k) in the
 *   sort's entry test. With the outer sort loop not a loop.c loop, i's
 *   weighted refs fall to 43, below face's allocation priority, so face
 *   gets s0 and i s1 as in retail.
 * - n is the generic int temporary: track delta, sort-key swap and the
 *   next-object link (stored as s32, as the sort keys hold part pointers);
 *   its shared allocno gives the link retail's a2.
 * - Depth key: obj->x and the squared-term temporaries share w, the sum is
 *   accumulated in y; the fade is `y = z - 42566.4f; y /= 4729.6f;`.
 * - `z = gModelViewMtx[2][3] = expr;` gives retail's mov.s;
 *   `v = gObjDrawExtraPart; if (flags & 0x20000000) v = 0;` gives sltiu/negu/and.
 * - Chained vertex stores `dst[3] = dst[0] = ...`; gXformCursor/D_8007F7D4
 *   are one struct {dst, src}; the dist slot is read through t[1] (a giv)
 *   and the key slot through p. */
/* OFFROAD_TRAILING_ZERO_PADDING */
/* kmc-flags: -g */
#include "offroad_types.h"

typedef signed char s8;
#define NULL 0

typedef struct {
    float radius;
    u8 unk4[0x1C - 0x4];
    s32 lastVert;
    float *verts;
    u8 unk24[0x28 - 0x24];
    s32 lastFace;
    void *faces;
} Model;

typedef struct {
    float unk0;
    float dist;
    u8 unk8[0x14 - 0x8];
} Part;

typedef struct Object {
    struct Object *next;
    u8 unk4[0xC - 0x4];
    struct Object *link;
    u8 unk10[0x14 - 0x10];
    u32 flags;
    u16 slot;
    u8 unk1A[0x1C - 0x1A];
    s32 kind;
    s32 trackPos;
    s32 trackDelta;
    s32 depth[2];
    float x;
    float y;
    float z;
    s32 angles[3];
    u8 unk48[0x54 - 0x48];
    Model *model;
    u8 unk58[0x5C - 0x58];
    s32 alpha;
    float *base;
    s32 angle64;
    s32 angle68;
    float scale0;
    u8 unk70[0x74 - 0x70];
    s32 angle74;
    float scale1;
    u8 unk7C[0x80 - 0x7C];
    Part parts[4];
    u8 unkD0[4];
    s32 unkD4[3];
    s32 unkE0[3];
} Object;

typedef struct {
    u8 unk0[0xC];
    float m[3][4];
    float eye[3];
} Camera;

typedef struct {
    s32 key;
    float dist;
} SortEntry;

extern s32 gScreenBlanked;
extern Object *gObjActiveList;
extern Camera *gCamera;
extern float gModelViewMtx[3][4];
extern float gObjRotMtx[3][4];
extern float gBillboardMtx[3][4];
extern float gEyeObjSpace[3];
extern s32 gViewIndex;
extern u8 gDrawAlpha;
extern s32 gDrawModelRadius;
extern float gFocalLength;
extern s32 gCameraTrackDist[];
extern s32 gWindowForward[];
extern s32 gPathDirection;
extern s32 gTrackHalfLength;
extern s32 gTrackLengthNeg;
extern s32 gTrackLenNegHalf;
extern s32 gPathWrapLength;
extern s32 gObjLod;
extern Model *gObjLodModel;
extern s32 gObjDrawExtraPart;
extern s32 gObjDrawExtraPartCur;
extern float *gObjSlotRotMtx[];
extern s32 gXformVerts[];
extern u32 gObjNearDrawMask;
extern struct {
    s32 *dst;
    float *src;
} gXformCursor;
extern float *gBspVerts;
extern s32 gCullPartMtx[];
extern s32 *gTruckWheelVerts[];
extern s32 gWheelEulerAngles[2];
extern float gFrontWheelMtx[];
extern float gRearWheelMtx[];
extern u32 gObjFlagPersistent;
extern s32 D_8007F814;
extern s32 D_8007F818;
extern float gSortGridPoints[27][3];
extern SortEntry D_800D5428[27];
extern s32 gWheelDrawn[4];
extern Object *gDrawObj;

extern void GfxBuildBillboardMtx(void);
extern float AngleSinCosLerp(s32, float *);
extern void MtxMulEuler(s32 *, float (*)[4], float (*)[4]);
extern void MtxSetRotY(s32, float (*)[4]);
extern void MtxEuler(s32 *, void *);
extern void MtxMulRot33(float (*)[4], float (*)[4], float (*)[4]);
extern void MtxEulerTrans(s32 *, void *, void *);
extern void VecTransformProject(float (*)[4], float **, s32, s32 **);
extern void GfxDrawMesh(Object *, Model *, s32 *);
extern void GfxDrawFace(Object *, void *, s32 *);
extern void ModelDrawBsp(Object *, void *);
extern void ObjDrawPlaneCulledPart(Object *, s32);
extern void ObjXformVertsOffsetY(float, float *, s32 **, Object *);
extern void ObjXformWheelFull(float, Part *, float *, Object *, float (*)[4]);
extern void ObjXformWheelQuad(float, Part *, float *, Object *, float (*)[4]);

/* Draw every object in the sorted object list: depth key, distance fade,
 * screen culling, level of detail, model matrix, vertex transform and the
 * face renderers. */
void ObjDrawAll(void)
{
    float r;
    s32 n;
    s32 tmp;
    float ez2;
    float ez;
    float px;
    float py;
    float pz;
    Object *obj;
    Model *model;
    float *slot;
    float x;
    float y;
    float z;
    float u;
    float w;
    float s;
    float d;
    float a;
    float b;
    float c;
    u32 mode;
    s32 level;
    float *src;
    s32 *dst;
    s32 depth;
    s32 adjust;
    u32 flags;
    s32 i;
    s32 k;
    float *p;
    float *q;
    SortEntry *e;
    SortEntry *t;
    s32 *key;
    s32 *faces;
    s32 *face;
    float *m;

    if (gScreenBlanked != 0) {
        return;
    }
    GfxBuildBillboardMtx();
    obj = gObjActiveList;
    if (obj == NULL) {
        return;
    }
top:
    {
        flags = obj->flags;
        if (flags & 0xC) {
            goto far;
        }
        if (flags & 2) {
            gModelViewMtx[0][3] = obj->x;
            gModelViewMtx[1][3] = obj->z;
            gModelViewMtx[2][3] = obj->z;
            z = obj->z;
            depth = z;
        } else {
        far:
            w = obj->x;
            y = obj->y;
            z = obj->z;
            u = gCamera->m[0][0] * w + gCamera->m[0][1] * y + gCamera->m[0][2] * z + gCamera->m[0][3];
            gModelViewMtx[0][3] = u;
            b = gCamera->m[1][0] * w + gCamera->m[1][1] * y + gCamera->m[1][2] * z + gCamera->m[1][3];
            gModelViewMtx[1][3] = b;
            z = gModelViewMtx[2][3] = gCamera->m[2][0] * w + gCamera->m[2][1] * y + gCamera->m[2][2] * z + gCamera->m[2][3];
            y = u * 0.03125f;
            y *= y;
            w = z * 0.03125f;
            w *= w;
            y += w;
            w = b * 0.03125f;
            w *= w;
            y += w;
            if (z < 0.0f) {
                y = -y;
            }
            depth = y; }
        model = obj->model;
        obj->depth[gViewIndex] = depth;
        gDrawAlpha = 0xFF;
        if (!(obj->flags & 0x2000)) {
            if ((obj->alpha & 0x60000000) == 0x60000000) {
                gDrawAlpha = obj->alpha;
            } else if (z >= 47296.0f) {
                gDrawAlpha = 0;
            } else if (z > 42566.4f) {
                y = z - 42566.4f;
                y /= 4729.6f;
                gDrawAlpha = 255.0f - y * 255.0f;
            }
        }
        y = model->radius;
        gDrawModelRadius = y;
        if (!(z - y >= 47296.0f)) {
            z += y;
            if (!(z < 0.0f)) {
                if (!(z < 1.0f)) {
                    z = gFocalLength / z;
                    y *= z;
                    w = gModelViewMtx[0][3] * z;
                    if (w + y < -256.0f) {
                        goto skip;
                    }
                    if (w - y > 256.0f) {
                        goto skip;
                    }
                    w = gModelViewMtx[1][3] * z;
                    if (w + y < -200.0f) {
                        goto skip;
                    }
                    if (w - y > 200.0f) {
                        goto skip;
                    }
                }
                level = 0;
                if (obj->flags & 0x20) {
                    n = obj->trackPos;
                    n -= gCameraTrackDist[gViewIndex];
                    if (gWindowForward[gViewIndex] == gPathDirection) {
                        adjust = 0;
                        if (gTrackHalfLength < n) {
                            adjust = gTrackLengthNeg;
                        }
                        if (n <= gTrackLenNegHalf) {
                            adjust = gPathWrapLength;
                        }
                        n += adjust;
                        obj->trackDelta = n;
                        if (obj->flags & 0x2080) {
                            if (obj->flags & 0x2000) {
                                if (n >= 0x1000) {
                                    if (n < 0x2400) {
                                        level = 1;
                                        model = (Model *)((u8 *)model + 0x14);
                                    } else {
                                        level = 2;
                                        model = (Model *)((u8 *)model + 0x28);
                                    }
                                }
                            } else if (n >= 0x2C00) {
                                if (!(obj->flags & 0x40) || n < 0x3400) {
                                    level = 1;
                                    model = (Model *)((u8 *)model + 0x14);
                                } else {
                                    level = 2;
                                    model = (Model *)((u8 *)model + 0x28);
                                }
                            }
                        } else if (n >= 0x1C00) {
                            if (!(obj->flags & 0x40) || n < 0x2400) {
                                level = 1;
                                model = (Model *)((u8 *)model + 0x14);
                            } else {
                                level = 2;
                                model = (Model *)((u8 *)model + 0x28);
                            }
                        }
                    }
                }
                gObjLod = level;
                gObjLodModel = model;
                level = gObjDrawExtraPart;
                if (obj->flags & 0x20000000) {
                    level = 0;
                }
                gObjDrawExtraPartCur = level;
                mode = obj->flags;
                if (!(mode & 4)) {
                    if (!(mode & 2)) {
                        if (!(mode & 0x2008)) {
                            if (mode & 1) {
                                goto cam;
                            }
                            if (mode & 0x10) {
                                s = AngleSinCosLerp(obj->angles[1], &c);
                                d = -s;
                                gModelViewMtx[0][0] = gCamera->m[0][0] * c + gCamera->m[0][2] * d;
                                gModelViewMtx[0][1] = gCamera->m[0][1];
                                gModelViewMtx[0][2] = gCamera->m[0][0] * s + gCamera->m[0][2] * c;
                                gModelViewMtx[1][0] = gCamera->m[1][0] * c + gCamera->m[1][2] * d;
                                gModelViewMtx[1][1] = gCamera->m[1][1];
                                gModelViewMtx[1][2] = gCamera->m[1][0] * s + gCamera->m[1][2] * c;
                                gModelViewMtx[2][0] = gCamera->m[2][0] * c + gCamera->m[2][2] * d;
                                gModelViewMtx[2][1] = gCamera->m[2][1];
                                gModelViewMtx[2][2] = gCamera->m[2][0] * s + gCamera->m[2][2] * c;
                            } else {
                                MtxMulEuler(obj->angles, gCamera->m, gModelViewMtx);
                            }
                        } else {
                            goto test2000;
                        test10:
                            if (mode & 0x10) {
                                MtxSetRotY(obj->angles[1], gObjRotMtx);
                                c = gObjRotMtx[0][0];
                                d = gObjRotMtx[2][0];
                                s = gObjRotMtx[0][2];
                                gModelViewMtx[0][0] = gCamera->m[0][0] * c + gCamera->m[0][2] * d;
                                gModelViewMtx[0][1] = gCamera->m[0][1];
                                gModelViewMtx[0][2] = gCamera->m[0][0] * s + gCamera->m[0][2] * c;
                                gModelViewMtx[1][0] = gCamera->m[1][0] * c + gCamera->m[1][2] * d;
                                gModelViewMtx[1][1] = gCamera->m[1][1];
                                gModelViewMtx[1][2] = gCamera->m[1][0] * s + gCamera->m[1][2] * c;
                                gModelViewMtx[2][0] = gCamera->m[2][0] * c + gCamera->m[2][2] * d;
                                gModelViewMtx[2][1] = gCamera->m[2][1];
                                gModelViewMtx[2][2] = gCamera->m[2][0] * s + gCamera->m[2][2] * c;
                                goto common;
                            }
                            goto mul;
                        test2000:
                            if (mode & 0x2000) {
                                slot = gObjSlotRotMtx[obj->slot];
                                if (slot != NULL) {
                                    gObjSlotRotMtx[obj->slot] = NULL;
                                    gObjRotMtx[0][0] = slot[0];
                                    gObjRotMtx[0][1] = slot[1];
                                    gObjRotMtx[0][2] = slot[2];
                                    gObjRotMtx[0][3] = slot[3];
                                    gObjRotMtx[1][0] = slot[4];
                                    gObjRotMtx[1][1] = slot[5];
                                    gObjRotMtx[1][2] = slot[6];
                                    gObjRotMtx[1][3] = slot[7];
                                    gObjRotMtx[2][0] = slot[8];
                                    gObjRotMtx[2][1] = slot[9];
                                    gObjRotMtx[2][2] = slot[10];
                                    gObjRotMtx[2][3] = slot[11];
                                } else {
                                mul:
                                    MtxEuler(obj->angles, gObjRotMtx);
                                }
                                MtxMulRot33(gCamera->m, gObjRotMtx, gModelViewMtx);
                                goto common;
                            }
                            if (!(mode & 1)) {
                                goto test10;
                            }
                        cam:
                            gModelViewMtx[0][0] = gCamera->m[0][0];
                            gModelViewMtx[0][1] = gCamera->m[0][1];
                            gModelViewMtx[0][2] = gCamera->m[0][2];
                            gModelViewMtx[1][0] = gCamera->m[1][0];
                            gModelViewMtx[1][1] = gCamera->m[1][1];
                            gModelViewMtx[1][2] = gCamera->m[1][2];
                            gModelViewMtx[2][0] = gCamera->m[2][0];
                            gModelViewMtx[2][1] = gCamera->m[2][1];
                            gModelViewMtx[2][2] = gCamera->m[2][2];
                        }
                    } else if (!(mode & 1)) {
                        MtxEulerTrans(obj->angles, &obj->x, gModelViewMtx);
                    } else {
                        x = obj->x;
                        s = obj->y;
                        i = model->lastVert;
                        d = 0.75f;
                        src = model->verts;
                        dst = gXformVerts;
                        c = 0.0f;
                        goto transform;
                    }
                } else {
                    gModelViewMtx[0][0] = gBillboardMtx[0][0];
                    gModelViewMtx[0][1] = gBillboardMtx[0][1];
                    gModelViewMtx[0][2] = gBillboardMtx[0][2];
                    gModelViewMtx[1][0] = gBillboardMtx[1][0];
                    gModelViewMtx[1][1] = gBillboardMtx[1][1];
                    gModelViewMtx[1][2] = gBillboardMtx[1][2];
                    gModelViewMtx[2][0] = gBillboardMtx[2][0];
                    gModelViewMtx[2][1] = gBillboardMtx[2][1];
                    gModelViewMtx[2][2] = gBillboardMtx[2][2];
                    dst = gXformVerts;
                    if (!(obj->flags & 2)) {
                        c = gModelViewMtx[2][3];
                        if ((obj->flags & gObjNearDrawMask) != gObjNearDrawMask && gModelViewMtx[2][3] < 640.0f) {
                            goto skip;
                        }
                        src = model->verts;
                        VecTransformProject(gModelViewMtx, &src, 3, &dst);
                    } else {
                        a = gFocalLength / gModelViewMtx[2][3];
                        c = gModelViewMtx[2][3];
                        d = a - 0.45f;
                        d *= 0.6f;
                        d += 0.45f;
                        i = model->lastVert;
                        src = model->verts;
                        x = gModelViewMtx[0][3] * a;
                        s = gModelViewMtx[1][3] * a;
                    transform:
                        for (; i >= 0; i--) {
                            dst[3] = dst[0] = d * src[0] + x;
                            dst[1] = dst[4] = d * src[1] + s;
                            dst[2] = src[2] + c;
                            src += 3;
                            dst += 6;
                        }
                    }
                    goto done;
                }
            common:
                i = model->lastVert;
                src = model->verts;
                dst = gXformVerts;
                VecTransformProject(gModelViewMtx, &src, i, &dst);
            done:
                gXformCursor.src = src;
                gXformCursor.dst = dst;
                if (obj->flags & 0x2008) {
                    goto big;
                }
            draw:
                if (model->lastVert < 32) {
                    GfxDrawMesh(obj, model, gXformVerts);
                } else {
                    face = model->faces;
                    for (i = model->lastFace; i >= 0; i--) {
                        GfxDrawFace(obj, face, gXformVerts);
                        face += 6;
                    }
                }
                goto skip;
            eye:
                x = gCamera->eye[0] - obj->x;
                ez = gCamera->eye[2] - obj->z;
                s = gCamera->eye[1] - obj->y;
                c = ez;
                if (obj->flags & 1) {
                    gEyeObjSpace[0] = x;
                    gEyeObjSpace[1] = s;
                    gEyeObjSpace[2] = ez;
                } else {
                    gEyeObjSpace[0] = x * gObjRotMtx[0][0] + s * gObjRotMtx[1][0] + ez * gObjRotMtx[2][0];
                    gEyeObjSpace[1] = x * gObjRotMtx[0][1] + s * gObjRotMtx[1][1] + ez * gObjRotMtx[2][1];
                    gEyeObjSpace[2] = x * gObjRotMtx[0][2] + s * gObjRotMtx[1][2] + ez * gObjRotMtx[2][2];
                }
                ModelDrawBsp(obj, model->faces);
                goto skip;
            wheels:
                gWheelEulerAngles[0] = obj->angle68;
                if (obj->flags & 0x800000) {
                    if (gObjLod == 2) {
                        goto wheels0;
                    }
                        gWheelEulerAngles[1] = obj->angle64;
                        MtxEuler(gWheelEulerAngles, gFrontWheelMtx);
                        ObjXformWheelFull(obj->scale0, &obj->parts[0], gFrontWheelMtx, obj, gModelViewMtx);
                        ObjXformWheelFull(obj->scale0, &obj->parts[1], gFrontWheelMtx, obj, gModelViewMtx);
                        gWheelEulerAngles[0] = obj->angle74;
                        gWheelEulerAngles[1] = 0;
                        MtxEuler(gWheelEulerAngles, gRearWheelMtx);
                        ObjXformWheelFull(obj->scale1, &obj->parts[2], gRearWheelMtx, obj, gModelViewMtx);
                        ObjXformWheelFull(obj->scale1, &obj->parts[3], gRearWheelMtx, obj, gModelViewMtx);
                    goto draw;
                }
                if (gObjLod != 0) {
                    goto draw;
                }
            wheels0:
                    gWheelEulerAngles[1] = 0;
                    MtxEuler(gWheelEulerAngles, gFrontWheelMtx);
                    ObjXformWheelQuad(obj->scale0, &obj->parts[0], gFrontWheelMtx, obj, gModelViewMtx);
                    ObjXformWheelQuad(obj->scale0, &obj->parts[1], gFrontWheelMtx, obj, gModelViewMtx);
                    gWheelEulerAngles[0] = obj->angle74;
                    MtxEuler(gWheelEulerAngles, gRearWheelMtx);
                    ObjXformWheelQuad(obj->scale1, &obj->parts[2], gRearWheelMtx, obj, gModelViewMtx);
                    ObjXformWheelQuad(obj->scale1, &obj->parts[3], gRearWheelMtx, obj, gModelViewMtx);
                goto draw;
            big:
                gBspVerts = model->verts;
                if (!(obj->flags & 0x2000)) {
                    goto eye;
                }
                if (gObjDrawExtraPartCur != 0) {
                    MtxEulerTrans(obj->unkE0, obj->unkD4, gCullPartMtx);
                    ObjDrawPlaneCulledPart(obj, *(s32 *)obj->unkD0);
                }
                if (obj->flags & 0x800000) {
                    goto wheels;
                }
                if (gObjLod == 2) {
                    goto draw;
                }
                x = gCamera->eye[0] - obj->x;
                s = gCamera->eye[1] - obj->y;
                ez2 = gCamera->eye[2] - obj->z;
                c = ez2;
                gEyeObjSpace[0] = x * gObjRotMtx[0][0] + s * gObjRotMtx[1][0] + ez2 * gObjRotMtx[2][0];
                gEyeObjSpace[1] = x * gObjRotMtx[0][1] + s * gObjRotMtx[1][1] + ez2 * gObjRotMtx[2][1];
                gEyeObjSpace[2] = x * gObjRotMtx[0][2] + s * gObjRotMtx[1][2] + ez2 * gObjRotMtx[2][2];
                if (gObjLod == 0) {
                    dst = gTruckWheelVerts[obj->kind];
                    if (dst != NULL) {
                        ObjXformVertsOffsetY(obj->parts[0].dist - *obj->base, obj->model->verts, &dst, obj);
                        ObjXformVertsOffsetY(obj->parts[1].dist - *obj->base, obj->model->verts, &dst, obj);
                        ObjXformVertsOffsetY(obj->parts[2].dist - *obj->base, obj->model->verts, &dst, obj);
                        ObjXformVertsOffsetY(obj->parts[3].dist - *obj->base, obj->model->verts, &dst, obj);
                    }
                }
                gWheelEulerAngles[0] = obj->angle68;
                gWheelEulerAngles[1] = obj->angle64;
                MtxEuler(gWheelEulerAngles, gFrontWheelMtx);
                gWheelEulerAngles[0] = obj->angle74;
                gWheelEulerAngles[1] = 0;
                MtxEuler(gWheelEulerAngles, gRearWheelMtx);
                if (obj->flags & gObjFlagPersistent) {
                    D_8007F814 = (obj->flags >> 20) & 2;
                    D_8007F818 = (obj->flags >> 19) & 2;
                }
                i = 26;
                p = gSortGridPoints[0];
                dst = (s32 *)D_800D5428;
                m = gModelViewMtx[0];
                q = p + 2;
                for (; i >= 0; i--) {
                    px = *p;
                    py = q[-1];
                    pz = *q;
                    w = px * m[0] + py * m[1] + pz * m[2] + m[3];
                    y = px * m[4] + py * m[5] + pz * m[6] + m[7];
                    z = px * m[8] + py * m[9] + pz * m[10] + m[11];
                    q += 3;
                    p += 3;
                    *dst = i;
                    dst++;
                    *(float *)dst = w * w + y * y + z * z;
                    dst++;
                }
                gWheelDrawn[0] = 0;
                gWheelDrawn[1] = 0;
                gWheelDrawn[2] = 0;
                gWheelDrawn[3] = 0;
                faces = model->faces;
                k = 25;
                dst = (s32 *)D_800D5428;
            sort:
                {
                    t = (SortEntry *)dst + k;
                    p = (float *)&t[1].key;
                    for (i = k; i >= 0; i--) {
                        y = t[1].dist;
                        r = ((SortEntry *)dst)->dist;
                        if (!(y <= r)) {
                            n = *(s32 *)p;
                            tmp = dst[0];
                            dst[0] = n;
                            *(s32 *)p = tmp;
                            ((SortEntry *)dst)->dist = y;
                            t[1].dist = r;
                        }
                        t--;
                        p -= 2;
                    }
                    *dst = faces[*dst];
                    dst += 2;
                }
                if (--k >= 0) {
                    goto sort;
                }
                *dst = faces[*dst];
                gDrawObj = obj;
                i = 0;
                e = D_800D5428;
                for (; i < 27; i++) {
                    if (e->key != 0) {
                        ModelDrawBsp(obj, (void *)e->key);
                    }
                    e++;
                }
            }
        }
    skip:
        n = (s32)obj->next;
        obj->next = obj->link;
        obj = (Object *)n;
    }
    if (obj != NULL) {
        goto top;
    }
}
