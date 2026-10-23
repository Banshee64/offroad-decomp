/* Parked non-matching draft (2026-10-22): kscore 239 of 1,263 lines, 54
 * with registers masked. Object render loop (depth key, distance fade,
 * screen culling, level of detail, model matrix, vertex transform and the
 * face renderers / BSP walk with a 27-entry part sort). -g.
 * Structure recovered:
 * - The object loop is not a loop loop.c sees (written with a label here):
 *   retail hoists no global addresses out of it.
 * - The matrix dispatch nests negated flag tests (4, 2, 0x2008, 1, 0x10);
 *   the 0x2008 branch's layout (rotation block before the 0x2000 slot test,
 *   shared func_800433A4/func_800130C0 tail, shared camera copy) is written
 *   with labels here; it probably comes from jump.c's then/else swap plus
 *   cross-jumping of a structured original.
 * - One func_80017370 call after the dispatch; the flag-4 path jumps past
 *   it. The LOD-0 "big" path, wheel paths (func_80013238/func_80013260 with
 *   a re-tested 0x800000 bit) and the !0x2000 eye path are laid out after
 *   the draw block as in retail.
 * - `z = D_80103BB8[2][3] = expr;` (chained assignment) gives retail's
 *   mov.s; the depth sum reuses the input variables.
 * - `v = D_8007F804; if (flags & 0x20000000) v = 0;` gives retail's
 *   branch-free sltiu/negu/and.
 * - The 27-entry transform loop uses a matrix pointer and splits
 *   `*dst = i; dst++;`.
 * Left: float/int register allocation. The float variables are named by
 *   role (scratch climb over role->variable assignments reached 239);
 *   retail's register use suggests one variable for depth x / cull temp /
 *   sorted x (f20), one for depth y / radius / sorted y (f12), z (f14), and
 *   shared sprite/eye/sort-input variables (f8, f16, f18). The fade's
 *   (z - 42566.4) / 4729.6 also goes through a named temporary in retail.
 * 2026-10-22 (pass 33): 236/51 -> 214/51. The fade goes through y
 *   (`y = (z - 42566.4f) / 4729.6f; D_800D5500 = 255.0f - y * 255.0f;`)
 *   and the LOD track delta shares n with the vertex counts.
 * 2026-10-22 (pass 34): 214/51 -> 147/31 masked.
 *   - Fixed a real bug: the depth row is m[2][0]*x + m[2][1]*y +
 *     m[2][2]*z (the draft read y and an uninitialised w).
 *   - The LOD level and the dispatch flags use their own short-lived
 *     locals (level, mode): retail keeps them in caller-saved registers.
 *   - The 27-entry transform loop loads px/py/pz into loop-local
 *     variables so the products tie as in retail; the screen-space
 *     transform's y offset uses s, and its first int result its own ix.
 *   - Eye-relative z in the two sprite paths uses its own locals (ez, ez2).
 *   Left: the transform loop counter (retail s1) and d register, and
 *   several load/store schedule swaps. */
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

extern s32 D_8015E5B4;
extern Object *D_8012C270;
extern Camera *D_80100100;
extern float D_80103BB8[3][4];
extern float D_800969C0[3][4];
extern float D_800970F0[3][4];
extern float D_80101F20[3];
extern s32 D_8006D0A0;
extern u8 D_800D5500;
extern s32 D_8007F7C4;
extern float D_8006D090;
extern s32 D_801001A0[];
extern s32 D_80105978[];
extern s32 D_801067A4;
extern s32 D_8010205C;
extern s32 D_8012C250;
extern s32 D_80094A68;
extern s32 D_800903E4;
extern s32 D_8007F7F4;
extern Model *D_80101F60;
extern s32 D_8007F804;
extern s32 D_8007F808;
extern float *D_801032F0[];
extern s32 D_800FE110[];
extern u32 D_8007F97C;
extern float *D_8007F7D4;
extern s32 *D_8007F7D0;
extern float *D_8007F7C8;
extern s32 D_801067F0[];
extern s32 *D_8007FC70[];
extern s32 D_80103AE4[2];
extern float D_80105F70[];
extern float D_801021C8[];
extern u32 D_8007F964;
extern s32 D_8007F814;
extern s32 D_8007F818;
extern float D_8007FCA0[27][3];
extern SortEntry D_800D5428[27];
extern s32 D_80103AC8[4];
extern Object *D_800903F8;

extern void func_80012F90(void);
extern float func_8004239C(s32, float *);
extern void func_80043118(s32 *, float (*)[4], float (*)[4]);
extern void func_80041FEC(s32, float (*)[4]);
extern void func_800433A4(s32 *, void *);
extern void func_800130C0(float (*)[4], float (*)[4], float (*)[4]);
extern void func_80042A80(s32 *, void *, void *);
extern void func_80017370(float (*)[4], float **, s32, s32 **);
extern void func_80014820(Object *, Model *, s32 *);
extern void func_80013E7C(Object *, void *, s32 *);
extern void func_8001364C(Object *, void *);
extern void func_80013AC8(Object *, s32);
extern void func_80013450(float, float *, s32 **, Object *);
extern void func_80013238(float, Part *, float *, Object *, float (*)[4]);
extern void func_80013260(float, Part *, float *, Object *, float (*)[4]);

/* Draw every object in the sorted object list: depth key, distance fade,
 * screen culling, level of detail, model matrix, vertex transform and the
 * face renderers. */
void func_80011BD0(void)
{
    s32 ix;
    float ez2;
    float ez;
    float px;
    float py;
    float pz;
    Object *obj;
    Object *next;
    Model *model;
    float *slot;
    float x;
    float y;
    float z;
    float u;
    float v;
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
    s32 n;
    s32 lod;
    s32 depth;
    s32 adjust;
    u32 flags;
    s32 i;
    s32 k;
    float *p;
    float *q;
    SortEntry *e;
    s32 *faces;
    s32 *face;
    float *m;

    if (D_8015E5B4 != 0) {
        return;
    }
    func_80012F90();
    obj = D_8012C270;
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
            D_80103BB8[0][3] = obj->x;
            D_80103BB8[1][3] = obj->z;
            D_80103BB8[2][3] = obj->z;
            z = obj->z;
            depth = z;
        } else {
        far:
            v = obj->x;
            y = obj->y;
            z = obj->z;
            u = D_80100100->m[0][0] * v + D_80100100->m[0][1] * y + D_80100100->m[0][2] * z + D_80100100->m[0][3];
            D_80103BB8[0][3] = u;
            b = D_80100100->m[1][0] * v + D_80100100->m[1][1] * y + D_80100100->m[1][2] * z + D_80100100->m[1][3];
            D_80103BB8[1][3] = b;
            z = D_80103BB8[2][3] = D_80100100->m[2][0] * v + D_80100100->m[2][1] * y + D_80100100->m[2][2] * z + D_80100100->m[2][3];
            w = u * 0.03125f;
            w *= w;
            y = z * 0.03125f;
            y *= y;
            w += y;
            y = b * 0.03125f;
            y *= y;
            w += y;
            if (z < 0.0f) {
                w = -w;
            }
            depth = w;
        }
        model = obj->model;
        obj->depth[D_8006D0A0] = depth;
        D_800D5500 = 0xFF;
        if (!(obj->flags & 0x2000)) {
            if ((obj->alpha & 0x60000000) == 0x60000000) {
                D_800D5500 = obj->alpha;
            } else if (z >= 47296.0f) {
                D_800D5500 = 0;
            } else if (z > 42566.4f) {
                y = (z - 42566.4f) / 4729.6f;
                D_800D5500 = 255.0f - y * 255.0f;
            }
        }
        y = model->radius;
        D_8007F7C4 = y;
        if (!(z - y >= 47296.0f)) {
            z += y;
            if (!(z < 0.0f)) {
                if (!(z < 1.0f)) {
                    z = D_8006D090 / z;
                    y *= z;
                    w = D_80103BB8[0][3] * z;
                    if (w + y < -256.0f) {
                        goto skip;
                    }
                    if (w - y > 256.0f) {
                        goto skip;
                    }
                    w = D_80103BB8[1][3] * z;
                    if (w + y < -200.0f) {
                        goto skip;
                    }
                    if (w - y > 200.0f) {
                        goto skip;
                    }
                }
                level = 0;
                if (obj->flags & 0x20) {
                    n = obj->trackPos - D_801001A0[D_8006D0A0];
                    if (D_80105978[D_8006D0A0] == D_801067A4) {
                        adjust = 0;
                        if (D_8010205C < n) {
                            adjust = D_8012C250;
                        }
                        if (n <= D_80094A68) {
                            adjust = D_800903E4;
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
                D_8007F7F4 = level;
                D_80101F60 = model;
                level = D_8007F804;
                if (obj->flags & 0x20000000) {
                    level = 0;
                }
                D_8007F808 = level;
                mode = obj->flags;
                if (!(mode & 4)) {
                    if (!(mode & 2)) {
                        if (!(mode & 0x2008)) {
                            if (mode & 1) {
                                goto cam;
                            }
                            if (mode & 0x10) {
                                s = func_8004239C(obj->angles[1], &c);
                                d = -s;
                                D_80103BB8[0][0] = D_80100100->m[0][0] * c + D_80100100->m[0][2] * d;
                                D_80103BB8[0][1] = D_80100100->m[0][1];
                                D_80103BB8[0][2] = D_80100100->m[0][0] * s + D_80100100->m[0][2] * c;
                                D_80103BB8[1][0] = D_80100100->m[1][0] * c + D_80100100->m[1][2] * d;
                                D_80103BB8[1][1] = D_80100100->m[1][1];
                                D_80103BB8[1][2] = D_80100100->m[1][0] * s + D_80100100->m[1][2] * c;
                                D_80103BB8[2][0] = D_80100100->m[2][0] * c + D_80100100->m[2][2] * d;
                                D_80103BB8[2][1] = D_80100100->m[2][1];
                                D_80103BB8[2][2] = D_80100100->m[2][0] * s + D_80100100->m[2][2] * c;
                            } else {
                                func_80043118(obj->angles, D_80100100->m, D_80103BB8);
                            }
                        } else {
                            goto test2000;
                        test10:
                            if (mode & 0x10) {
                                func_80041FEC(obj->angles[1], D_800969C0);
                                c = D_800969C0[0][0];
                                d = D_800969C0[2][0];
                                a = D_800969C0[0][2];
                                D_80103BB8[0][0] = D_80100100->m[0][0] * c + D_80100100->m[0][2] * d;
                                D_80103BB8[0][1] = D_80100100->m[0][1];
                                D_80103BB8[0][2] = D_80100100->m[0][0] * a + D_80100100->m[0][2] * c;
                                D_80103BB8[1][0] = D_80100100->m[1][0] * c + D_80100100->m[1][2] * d;
                                D_80103BB8[1][1] = D_80100100->m[1][1];
                                D_80103BB8[1][2] = D_80100100->m[1][0] * a + D_80100100->m[1][2] * c;
                                D_80103BB8[2][0] = D_80100100->m[2][0] * c + D_80100100->m[2][2] * d;
                                D_80103BB8[2][1] = D_80100100->m[2][1];
                                D_80103BB8[2][2] = D_80100100->m[2][0] * a + D_80100100->m[2][2] * c;
                                goto common;
                            }
                            goto mul;
                        test2000:
                            if (mode & 0x2000) {
                                slot = D_801032F0[obj->slot];
                                if (slot != NULL) {
                                    D_801032F0[obj->slot] = NULL;
                                    D_800969C0[0][0] = slot[0];
                                    D_800969C0[0][1] = slot[1];
                                    D_800969C0[0][2] = slot[2];
                                    D_800969C0[0][3] = slot[3];
                                    D_800969C0[1][0] = slot[4];
                                    D_800969C0[1][1] = slot[5];
                                    D_800969C0[1][2] = slot[6];
                                    D_800969C0[1][3] = slot[7];
                                    D_800969C0[2][0] = slot[8];
                                    D_800969C0[2][1] = slot[9];
                                    D_800969C0[2][2] = slot[10];
                                    D_800969C0[2][3] = slot[11];
                                } else {
                                mul:
                                    func_800433A4(obj->angles, D_800969C0);
                                }
                                func_800130C0(D_80100100->m, D_800969C0, D_80103BB8);
                                goto common;
                            }
                            if (!(mode & 1)) {
                                goto test10;
                            }
                        cam:
                            D_80103BB8[0][0] = D_80100100->m[0][0];
                            D_80103BB8[0][1] = D_80100100->m[0][1];
                            D_80103BB8[0][2] = D_80100100->m[0][2];
                            D_80103BB8[1][0] = D_80100100->m[1][0];
                            D_80103BB8[1][1] = D_80100100->m[1][1];
                            D_80103BB8[1][2] = D_80100100->m[1][2];
                            D_80103BB8[2][0] = D_80100100->m[2][0];
                            D_80103BB8[2][1] = D_80100100->m[2][1];
                            D_80103BB8[2][2] = D_80100100->m[2][2];
                        }
                    } else if (!(mode & 1)) {
                        func_80042A80(obj->angles, &obj->x, D_80103BB8);
                    } else {
                        x = obj->x;
                        s = obj->y;
                        n = model->lastVert;
                        d = 0.75f;
                        src = model->verts;
                        dst = D_800FE110;
                        c = 0.0f;
                        goto transform;
                    }
                } else {
                    D_80103BB8[0][0] = D_800970F0[0][0];
                    D_80103BB8[0][1] = D_800970F0[0][1];
                    D_80103BB8[0][2] = D_800970F0[0][2];
                    D_80103BB8[1][0] = D_800970F0[1][0];
                    D_80103BB8[1][1] = D_800970F0[1][1];
                    D_80103BB8[1][2] = D_800970F0[1][2];
                    D_80103BB8[2][0] = D_800970F0[2][0];
                    D_80103BB8[2][1] = D_800970F0[2][1];
                    D_80103BB8[2][2] = D_800970F0[2][2];
                    dst = D_800FE110;
                    if (!(obj->flags & 2)) {
                        c = D_80103BB8[2][3];
                        if ((obj->flags & D_8007F97C) != D_8007F97C && D_80103BB8[2][3] < 640.0f) {
                            goto skip;
                        }
                        src = model->verts;
                        func_80017370(D_80103BB8, &src, 3, &dst);
                    } else {
                        a = D_8006D090 / D_80103BB8[2][3];
                        x = D_80103BB8[0][3] * a;
                        n = model->lastVert;
                        src = model->verts;
                        c = D_80103BB8[2][3];
                        s = D_80103BB8[1][3] * a;
                        d = (a - 0.45f) * 0.6f;
                        d += 0.45f;
                    transform:
                        for (; n >= 0; n--) {
                            ix = d * src[0] + x;
                            dst[0] = ix;
                            dst[3] = ix;
                            k = d * src[1] + s;
                            dst[4] = k;
                            dst[1] = k;
                            dst[2] = src[2] + c;
                            src += 3;
                            dst += 6;
                        }
                    }
                    goto done;
                }
            common:
                n = model->lastVert;
                src = model->verts;
                dst = D_800FE110;
                func_80017370(D_80103BB8, &src, n, &dst);
            done:
                D_8007F7D4 = src;
                D_8007F7D0 = dst;
                if (obj->flags & 0x2008) {
                    goto big;
                }
            draw:
                if (model->lastVert < 32) {
                    func_80014820(obj, model, D_800FE110);
                } else {
                    face = model->faces;
                    for (i = model->lastFace; i >= 0; i--) {
                        func_80013E7C(obj, face, D_800FE110);
                        face += 6;
                    }
                }
                goto skip;
            eye:
                x = D_80100100->eye[0] - obj->x;
                ez = D_80100100->eye[2] - obj->z;
                s = D_80100100->eye[1] - obj->y;
                c = ez;
                if (obj->flags & 1) {
                    D_80101F20[0] = x;
                    D_80101F20[1] = s;
                    D_80101F20[2] = ez;
                } else {
                    D_80101F20[0] = x * D_800969C0[0][0] + s * D_800969C0[1][0] + ez * D_800969C0[2][0];
                    D_80101F20[1] = x * D_800969C0[0][1] + s * D_800969C0[1][1] + ez * D_800969C0[2][1];
                    D_80101F20[2] = x * D_800969C0[0][2] + s * D_800969C0[1][2] + ez * D_800969C0[2][2];
                }
                func_8001364C(obj, model->faces);
                goto skip;
            wheels:
                D_80103AE4[0] = obj->angle68;
                if (obj->flags & 0x800000) {
                    if (D_8007F7F4 == 2) {
                        goto wheels0;
                    }
                        D_80103AE4[1] = obj->angle64;
                        func_800433A4(D_80103AE4, D_80105F70);
                        func_80013238(obj->scale0, &obj->parts[0], D_80105F70, obj, D_80103BB8);
                        func_80013238(obj->scale0, &obj->parts[1], D_80105F70, obj, D_80103BB8);
                        D_80103AE4[1] = 0;
                        D_80103AE4[0] = obj->angle74;
                        func_800433A4(D_80103AE4, D_801021C8);
                        func_80013238(obj->scale1, &obj->parts[2], D_801021C8, obj, D_80103BB8);
                        func_80013238(obj->scale1, &obj->parts[3], D_801021C8, obj, D_80103BB8);
                    goto draw;
                }
                if (D_8007F7F4 != 0) {
                    goto draw;
                }
            wheels0:
                    D_80103AE4[1] = 0;
                    func_800433A4(D_80103AE4, D_80105F70);
                    func_80013260(obj->scale0, &obj->parts[0], D_80105F70, obj, D_80103BB8);
                    func_80013260(obj->scale0, &obj->parts[1], D_80105F70, obj, D_80103BB8);
                    D_80103AE4[0] = obj->angle74;
                    func_800433A4(D_80103AE4, D_801021C8);
                    func_80013260(obj->scale1, &obj->parts[2], D_801021C8, obj, D_80103BB8);
                    func_80013260(obj->scale1, &obj->parts[3], D_801021C8, obj, D_80103BB8);
                goto draw;
            big:
                D_8007F7C8 = model->verts;
                if (!(obj->flags & 0x2000)) {
                    goto eye;
                }
                if (D_8007F808 != 0) {
                    func_80042A80(obj->unkE0, obj->unkD4, D_801067F0);
                    func_80013AC8(obj, *(s32 *)obj->unkD0);
                }
                if (obj->flags & 0x800000) {
                    goto wheels;
                }
                if (D_8007F7F4 == 2) {
                    goto draw;
                }
                v = D_80100100->eye[0] - obj->x;
                s = D_80100100->eye[1] - obj->y;
                ez2 = D_80100100->eye[2] - obj->z;
                c = ez2;
                D_80101F20[0] = v * D_800969C0[0][0] + s * D_800969C0[1][0] + ez2 * D_800969C0[2][0];
                D_80101F20[1] = v * D_800969C0[0][1] + s * D_800969C0[1][1] + ez2 * D_800969C0[2][1];
                D_80101F20[2] = v * D_800969C0[0][2] + s * D_800969C0[1][2] + ez2 * D_800969C0[2][2];
                if (D_8007F7F4 == 0) {
                    dst = D_8007FC70[obj->kind];
                    if (dst != NULL) {
                        func_80013450(obj->parts[0].dist - *obj->base, obj->model->verts, &dst, obj);
                        func_80013450(obj->parts[1].dist - *obj->base, obj->model->verts, &dst, obj);
                        func_80013450(obj->parts[2].dist - *obj->base, obj->model->verts, &dst, obj);
                        func_80013450(obj->parts[3].dist - *obj->base, obj->model->verts, &dst, obj);
                    }
                }
                D_80103AE4[0] = obj->angle68;
                D_80103AE4[1] = obj->angle64;
                func_800433A4(D_80103AE4, D_80105F70);
                D_80103AE4[1] = 0;
                D_80103AE4[0] = obj->angle74;
                func_800433A4(D_80103AE4, D_801021C8);
                if (obj->flags & D_8007F964) {
                    D_8007F814 = (obj->flags >> 20) & 2;
                    D_8007F818 = (obj->flags >> 19) & 2;
                }
                lod = 26;
                p = D_8007FCA0[0];
                dst = (s32 *)D_800D5428;
                m = D_80103BB8[0];
                q = p + 2;
                for (; lod >= 0; lod--) {
                    px = *p;
                    py = q[-1];
                    pz = *q;
                    w = px * m[0] + py * m[1] + pz * m[2] + m[3];
                    y = px * m[4] + py * m[5] + pz * m[6] + m[7];
                    d = px * m[8] + py * m[9] + pz * m[10] + m[11];
                    q += 3;
                    p += 3;
                    *dst = lod;
                    dst++;
                    *(float *)dst = w * w + y * y + d * d;
                    dst++;
                }
                D_80103AC8[0] = 0;
                D_80103AC8[1] = 0;
                D_80103AC8[2] = 0;
                D_80103AC8[3] = 0;
                faces = model->faces;
                k = 25;
                dst = (s32 *)D_800D5428;
                do {
                    e = (SortEntry *)dst + k;
                    face = &e[1].key;
                    for (lod = k, q = &e[1].dist; lod >= 0; lod--) {
                        if (!(*q <= ((SortEntry *)dst)->dist)) {
                            n = *face;
                            *face = dst[0];
                            dst[0] = n;
                            d = ((SortEntry *)dst)->dist;
                            ((SortEntry *)dst)->dist = *q;
                            *q = d;
                        }
                        q -= 2;
                        face -= 2;
                    }
                    *dst = faces[*dst];
                    dst += 2;
                } while (--k >= 0);
                *dst = faces[*dst];
                D_800903F8 = obj;
                e = D_800D5428;
                for (lod = 0; lod < 27; lod++) {
                    if (e->key != 0) {
                        func_8001364C(obj, (void *)e->key);
                    }
                    e++;
                }
            }
        }
    skip:
        next = obj->next;
        obj->next = obj->link;
        obj = next;
    }
    if (obj != NULL) {
        goto top;
    }
}
