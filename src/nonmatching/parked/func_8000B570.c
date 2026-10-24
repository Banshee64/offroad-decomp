/* Non-matching draft (2026-10-15; pass 29 2026-10-22): kscore 873 raw /
 * 392 masked of 2,284 lines (from 1,280 / 566), size 9,016 of 9,140.
 * Control flow follows retail (post loop, then fence loop with two corner
 * passes). Pass 29:
 * - The corner tests are written as statements (one store per line), not a
 *   comma macro: retail's -g hazard nops sit between the [1].x/[1].z stores
 *   and the dot product. First pass: a nested if chain with `continue` and
 *   a single accept body; second pass: if/else with early `continue`s.
 * - Float tests written `!(x >= 0.0f)` where retail jumps on c.le (x >= 0).
 * - sqrtf of the new velocity comes after the 23.47 push and the [1]
 *   rescale (retail schedules those into the sqrt block).
 * Left: loop.c hoisting. Loop 1 hoists 1.0 and D_8010389C where retail
 * hoists 0.15 (move_movables: savings * lifetime * threshold vs insn_count,
 * threshold -3 per move). Loop 2 hoists &D_800880BC and the constant 1
 * (retail keeps both inline and addresses D_800880BC absolutely, while all
 * D_80088130 accesses go through $23/$17); this cascades into most of the
 * remaining register/addressing hunks. Remaining size gap is mostly that.
 * Tried: inline Side() helper (gets the nops but 9,304 bytes, worse),
 * D_800880BC as three scalars (worse), goto-label accept in pass 2
 * (387/869, kept the natural form).
 * 2026-10-22 (pass 33): 873/392 -> 643/303. Local declaration order climbed
 *   (873 -> 820), then int locals shared where their source lifetimes do
 *   not overlap (820 -> 643): the header count `total` and the sound kind
 *   share `kind`; the prop countdown `left` and the corner index share `i`.
 *   Float sharing and further declaration orders gave nothing. Left as
 *   above (loop.c hoisting: loop 1 moves 1.0 where retail moves 0.15 --
 *   0.15's movable has life 3 x savings 3, below threshold*life*savings >=
 *   575; loop 2 addresses D_80088130 absolutely where retail uses base
 *   registers, and hoists &D_800880BC where retail goes absolute).
 * 2026-10-22 (pass 34): 643/303 -> 169/75 masked.
 *   - D_800880B0 and D_800880C8 are Vec3f (x/z used): the in-struct
 *     stores stop sched hoisting the scalar loads (446 -> 319).
 *   - Section 2 reads prop->model->... at each use (retail reloads it
 *     after the global stores) instead of a cached model.
 *   - (E4 < 0) != (E0/E8 < 0) tests are written with != so jump.c lays
 *     the arms out as retail.
 *   - Corner loops compute c = &D_8007F880[i] from i (a DEST_REG giv the
 *     address givs combine into); the best-corner blocks read
 *     D_8007F880[best] / D_8007F87C[best] fields directly (index+base).
 *   - The section-1 path lookups are written per arm (retail loads
 *     r->node in each arm; cross-jumping merged the tails).
 *   - Debris velocity stores in vx, vy, vz order.
 *   - Fresh locals for the push scale (scale), the two grip blends
 *     (blend, blend2) and the radius/abs temp (reach): each is a
 *     short-lived variable in retail (caller-saved registers).
 *   Left: loop 1 hoists 1.0 where retail hoists 0.15 (move_movables
 *   threshold order), the &D_80088130/&D_800880BC s5/s6 swap, and the
 *   tail's per-arm r->node form (scores worse here).
 * 2026-10-23 (pass 35): 169/75 -> 82/34 masked.
 *   - The vz term is `k = r->vz; D_800880BC.z = D_800880BC.z *
 *     -((k < 0.0f ? -k : k) * 0.15f + 31.288889f);`: the conditional
 *     expression is not safe_from the .z MEM, so .z is loaded before the
 *     branch (retail), and the loop-1 movables change so 0.15 is hoisted
 *     and the &D_80088130/&D_800880BC s6/s5 roles come out as retail.
 *   - The tail looks the path up per arm into dx/dz with r->spinY stored
 *     per arm (cross-jumped as retail) and leaves the loop with `break`
 *     (retail jumps to the shared `lw v0` before the epilogue).
 *   - Loop 2's header sums into i (`i += b; i += n2;`) with b as the
 *     second count; the two best-corner indices are one variable (n1,
 *     retail s6 in both passes).
 *   - ang[0], ang[1], ang[2] stored in order; corner stores x, y, z per
 *     corner; D_80088118 = len * K on its own line before the > 1.0f test
 *     (retail's -g hazard nops); pass 2's |E8| goes through reach;
 *     D_800969AC is converted at each use (no dt temporary).
 *   - webs4.py renames (host-gcc checked): the sincos result in loop 1
 *     and loop 2's relative x use rr.
 *   Left: 1.0 vs 31.288889 in the loop-1 callee-saved FP registers
 *   (retail keeps 31.288889 in f30 and reloads 1.0 into f4), the arm-1
 *   sincos argument (retail `addiu a1,s5,8`, z through s8), the loop-1
 *   kind load (retail v1), loop 2's prop->x/z f6/f8 roles, the |E8| copy
 *   (mov.s) in both corner passes and pass 2's first-arm branch layout.
 * 2026-10-24 (pass 36): 82/34 -> 55 raw. Semantics checked against the
 *   pass-35 draft with a differential harness (scratch p36/b/semtest.py,
 *   1,000 seeds, 0 differences).
 *   - The push terms are conditional expressions: `D_800880BC.x =
 *     -((r->vx < 0.0f ? -r->vx : r->vx) * 0.15f + 31.288889f) *
 *     func_8004239C(..., &D_800880BC.z);` and the same for .z. fold()
 *     distributes the * 0.15 / + 31.288889 into both arms and jump2
 *     cross-jumps the tails back, giving retail's per-arm multiply,
 *     shared add and bc1tl/neg. Because the call sits inside the .x store,
 *     the store address (&D_800880BC) is forced into a register before the
 *     call and CSE writes the argument as that register + 8 (retail
 *     `addiu a1,s5,8`); .z is then addressed through s8.
 *   - Loop 2 reads prop->x/prop->z once into `len`/`reach`; `len` is then
 *     reused for the reach radius and squared in place (retail keeps x,
 *     radius and radius^2 in one register). The first relative x is dx.
 *   - Both height tests are written `pos->y + D_8012C264->y * 1.5f >
 *     prop->y + height`, which gives retail's schedule of the 1.5 multiply.
 *   Left: loop 1 hoists 1.0 (move_movables: savings 2 x life 6 x threshold
 *   52 = 624 >= 602 real insns). Retail cannot have hoisted it, and padding
 *   loop 1 with 23 empty asm statements (diagnostic only, not kept) brings
 *   the score to 31: retail's loop 1 had >= 625 real RTL insns, about two
 *   dozen more than this source, which later passes remove. With that,
 *   0.15/31.288889 get f28/f30 as retail. Also left: the header kind load
 *   (v1 in retail; splitting it from the sound kind swaps s0/s1), loop 1's
 *   radius temp (f6 in retail), the |E8| copy register (f2 in retail), the
 *   redundant `move a0` in a jal slot and pass 2's first-arm branch. */
/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    float x;
    float y;
    float z;
} Vec3f;

typedef struct {
    float radius;
    float x0;
    float y0;
    float z0;
    float x1;
    float height;
    float z1;
} Model;

typedef struct {
    u32 flags;
    Model *model;
    s32 unk8;
    s32 ident;
    s32 unk10;
    float x;
    float y;
    float z;
    s32 rotY;
} Prop; /* 0x24 bytes */

typedef struct {
    float unk00;
    float x1;
    float y;
    float z0;
    float x0;
    float unk14;
    float z1;
} Bounds;

typedef struct Debris {
    u8 unk0[0x18];
    float vx;
    float vy;
    float vz;
} Debris;

typedef struct {
    u8 unk0[0x18];
    s32 tag;
    u8 unk1C[0x30 - 0x1C];
    float x;
    float y;
    float z;
    u8 unk3C[0x58 - 0x3C];
    Debris *debris;
} Spark;

typedef struct Sound Sound;
struct Sound {
    u8 unk0[4];
    Sound *next;
    u8 unk8[0x18 - 0x8];
    s32 tag;
    u32 kind;
};

typedef struct {
    u8 unk0[0x30];
    float x;
    float y;
    float z;
    s32 unk3C;
} Camera;

typedef struct {
    u8 unk0[0x64];
    float inertia;
    u8 unk68[0x6C - 0x68];
    float ix;
    u8 unk70[0x74 - 0x70];
    float iy;
    u8 unk78[0x7C - 0x78];
    float iz;
} Tyre;

typedef struct {
    u32 flags;
    u8 unk4[0x40 - 0x4];
    s32 node;
    u8 unk44[0x5C - 0x44];
    float side;
    u8 unk60[0x6C - 0x60];
    Tyre *tyre;
    float x;
    float y;
    float z;
    float vx;
    float vy;
    float vz;
    float pushX;
    u8 unk8C[0x90 - 0x8C];
    float pushZ;
    u8 unk94[0xA0 - 0x94];
    float spinX;
    float spinY;
    float spinZ;
    u8 unkAC[0xF0 - 0xAC];
    float speed;
} Racer;

extern s32 *D_80090490;
extern u32 D_8007F988;
extern u32 D_8007F984;
extern u32 D_8007F954;
extern float D_80095F9C;
extern Bounds *D_8012C264;
extern float D_80103948;
extern float D_8010010C;
extern Vec3f D_80088130[4];
extern float D_8008813C, D_80088144, D_80088148, D_80088150, D_80088154, D_8008815C;
extern Vec3f D_800880B0;
extern Vec3f D_800880BC;
extern Vec3f D_800880C8;
extern Vec3f D_800880D4;
extern float D_800880E0, D_800880E4, D_800880E8, D_800880EC;
extern float D_800880F0, D_800880F4;
extern float D_800880F8, D_800880FC, D_80088100, D_80088104;
extern float D_80088108, D_8008810C, D_80088110, D_80088114;
extern float D_80088118, D_8008811C;
extern float D_80088120, D_80088124, D_80088128, D_8008812C;
extern Vec3f *D_8009040C;
extern Vec3f *D_80095780;
extern s32 D_80101F5C;
extern s32 D_8006DA10;
extern s32 D_80102058;
extern s32 D_8010389C[];
extern s32 D_801001AC[];
extern s32 D_801001BC[];
extern Sound *D_800970B4;
extern s32 D_80086A30[];
extern Camera *D_8012C2D4;
extern s32 D_801EC9C4;
extern s32 D_801EC8B8;
extern s32 D_800969AC;
extern Vec3f *D_8007F87C;
extern Vec3f *D_8007F880;
extern float *D_8007F8A8;
extern float *D_8007F8B8;
extern float *D_80103AF0;
extern s32 D_8012C594;
extern float func_80042A30(float);
extern float func_8004239C(s32, float *);
extern s32 func_80042868(float, float);
extern s32 func_800426E8(float, float);
extern void func_800433A4(s32 *, float *);
extern void func_80045808(Vec3f *, float *, Vec3f *, s32);
extern Spark *func_8002A558(s32 *, s32, void *);
extern s32 func_80018160(s32, Camera *, s32);
extern void func_80007AB0(Sound *, Racer *);
extern void func_80007AB8(Racer *, s32);
extern float func_80046738(Racer *);
extern void func_800476BC(s32);
extern void func_8001A4CC(Racer *, s32);
extern float func_8005D190(float);
extern float sqrtf(float);

#define DOT (D_80088130[0].x * D_80088130[1].x + D_80088130[0].z * D_80088130[1].z)

/* Collide the racer at `pos` with the solid track props: first the props
   flagged D_8007F988 (round posts, tested against the car's footprint),
   then the fences (line segments tested against the car's corners). */
s32 func_8000B570(Racer *r, Vec3f *pos)
{
    float reach;
    float blend2;
    float blend;
    s32 count;
    s32 *p;
    s32 kind;
    Model *model;
    Sound *snd;
    s32 result;
    Debris *debris;
    Vec3f *c;
    s32 ready;
    Spark *spark;
    float dz;
    s32 n1;
    s32 n2;
    Prop *prop;
    s32 i;
    s32 j;
    s32 d;
    s32 a;
    s32 b;
    u32 tag;
    float dx;
    s32 hits;
    float len;
    float scale;
    float t;

    result = 0;
    ready = 0;
    p = D_80090490;
    i = *p++;
    b = *p++;
    d = *p++;
    count = *p++;
    prop = (Prop *)(p + 3);
    kind = p[2];
    i += b;
    i += d;
    prop += i;
    i = kind - i;
    for (count--; count != -1; prop++, count--) {
        i--;
        if (!(prop->flags & D_8007F988)) {
            continue;
        }
        dz = prop->z - pos->z;
        model = prop->model;
        dx = prop->x - pos->x;
        reach = model->radius + D_80095F9C;
        if (reach * reach <= dz * dz + dx * dx) {
            continue;
        }
        if (pos->y + D_8012C264->y * 1.5f > prop->y + model->height) {
            continue;
        }
        if (!ready) {
            D_80088130[0].x = D_8012C264->x1 * D_80103948 + D_8012C264->z1 * 0.95f * D_8010010C;
            D_80088130[0].z = D_8012C264->x1 * -D_8010010C + D_8012C264->z1 * 0.95f * D_80103948;
            D_80088130[1].x = D_8012C264->x0 * D_80103948 + D_8012C264->z1 * 0.95f * D_8010010C;
            D_80088130[1].z = D_8012C264->x0 * -D_8010010C + D_8012C264->z1 * 0.95f * D_80103948;
            D_80088130[2].x = D_8012C264->x0 * D_80103948 + D_8012C264->z0 * 0.95f * D_8010010C;
            D_80088130[2].z = D_8012C264->x0 * -D_8010010C + D_8012C264->z0 * 0.95f * D_80103948;
            D_80088130[3].x = D_8012C264->x1 * D_80103948 + D_8012C264->z0 * 0.95f * D_8010010C;
            D_80088130[3].z = D_8012C264->x1 * -D_8010010C + D_8012C264->z0 * 0.95f * D_80103948;
            D_800880F8 = D_80088130[1].x - D_80088130[0].x;
            D_800880FC = D_80088130[1].z - D_80088130[0].z;
            ready = 1;
            D_80088100 = D_80088130[3].x - D_80088130[0].x;
            D_80088104 = D_80088130[3].z - D_80088130[0].z;
            if (D_800880F8 == 0.0f) {
                D_80088124 = func_80042A30(D_80088100);
            } else {
                D_80088124 = func_80042A30(D_80088104 * D_800880F8 - D_80088100 * D_800880FC);
            }
            if (D_80088100 == 0.0f) {
                D_80088120 = func_80042A30(D_800880F8);
            } else {
                D_80088120 = func_80042A30(D_80088104 * D_800880F8 - D_80088100 * D_800880FC);
            }
            D_80088108 = D_80088154 - D_80088148;
            D_8008810C = D_8008815C - D_80088150;
            D_80088110 = D_8008813C - D_80088148;
            D_80088114 = D_80088144 - D_80088150;
            if (D_80088108 != 0.0f) {
                D_8008812C = func_80042A30(D_80088114 * D_80088108 - D_80088110 * D_8008810C);
            } else {
                D_8008812C = func_80042A30(D_80088110);
            }
            if (D_80088110 == 0.0f) {
                D_80088128 = func_80042A30(D_80088108);
            } else {
                D_80088128 = func_80042A30(D_80088114 * D_80088108 - D_80088110 * D_8008810C);
            }
        }
        D_800880F0 = dx - D_80088130[0].x;
        D_800880F4 = dz - D_80088130[0].z;
        if (D_800880F8 == 0.0f) {
            D_8008811C = D_800880F0 * D_80088124;
        } else {
            D_8008811C = (D_800880F4 * D_800880F8 - D_800880F0 * D_800880FC) * D_80088124;
        }
        if (D_80088100 == 0.0f) {
            D_80088118 = D_800880F0 * D_80088120;
        } else {
            D_80088118 = (D_80088104 * D_800880F0 - D_80088100 * D_800880F4) * D_80088120;
        }
        if (D_8008811C < 0.0f || D_80088118 < 0.0f || D_8008811C > 1.0f || D_80088118 > 1.0f) {
            D_800880F0 = dx - D_80088148;
            D_800880F4 = dz - D_80088150;
            if (D_80088108 == 0.0f) {
                D_8008811C = D_800880F0 * D_8008812C;
            } else {
                D_8008811C = (D_800880F4 * D_80088108 - D_800880F0 * D_8008810C) * D_8008812C;
            }
            if (D_80088110 == 0.0f) {
                D_80088118 = D_800880F0 * D_80088128;
            } else {
                D_80088118 = (D_80088114 * D_800880F0 - D_80088110 * D_800880F4) * D_80088128;
            }
            if (D_8008811C < 0.0f || D_80088118 < 0.0f || D_8008811C > 1.0f || D_80088118 > 1.0f) {
                continue;
            }
        }
        result = 8;
        if (r->speed < 70.4f) {
            D_800880BC.x = -((r->vx < 0.0f ? -r->vx : r->vx) * 0.15f + 31.288889f) * func_8004239C(func_80042868(dx, dz), &D_800880BC.z);
            D_800880BC.z = D_800880BC.z * -((r->vz < 0.0f ? -r->vz : r->vz) * 0.15f + 31.288889f);
            D_800880BC.x -= r->vx;
            D_800880BC.z -= r->vz;
        } else {
            if (r->side < 0.5f) {
                dx = D_8009040C[r->node].x - pos->x;
                dz = D_8009040C[r->node].z - pos->z;
            } else {
                dx = D_80095780[r->node].x - pos->x;
                dz = D_80095780[r->node].z - pos->z;
            }
            D_800880BC.x = func_8004239C(func_80042868(dx, dz), &D_800880BC.z) * 70.4f;
            D_800880BC.z *= 70.4f;
            D_800880BC.x -= r->vx;
            D_800880BC.z -= r->vz;
            if (r->spinY >= 0.0f) {
                r->spinY = 0.36f;
            } else {
                r->spinY = -0.36f;
            }
            func_8001A4CC(r, 1);
        }
        tag = (D_80101F5C << 16) | 0x8000 | (i << 24);
        i = 0;
        for (j = 0; j < D_8006DA10; j++) {
            d = D_80101F5C - D_8010389C[j];
            d = (d < 0) ? d + D_80102058 : d;
            if (D_801001BC[j] + D_801001AC[j] >= d) {
                i = j + 1;
                break;
            }
        }
        if (i != 0) {
            for (snd = D_800970B4; snd != 0; snd = snd->next) {
                if (snd->tag == tag) {
                    break;
                }
            }
            if (snd != 0) {
                kind = snd->kind & D_8007F954;
                if (r->flags & 2) {
                    if ((u32)kind < 13) {
                        func_80018160(D_80086A30[kind], D_8012C2D4, 0xFF);
                    }
                    if (r->flags & 2) {
                        spark = func_8002A558(&D_801EC9C4, D_80101F5C, snd);
                        if (spark != 0) {
                            spark->tag = (D_80101F5C << 16) | 0x8000;
                            debris = spark->debris;
                            if (debris != 0) {
                                debris->vx = r->vx * 0.9f;
                                debris->vy = r->vy * 0.9f;
                                debris->vz = r->vz * 0.9f;
                            }
                        }
                    }
                }
                if (kind == 9) {
                    spark = func_8002A558(&D_801EC8B8, D_80101F5C, snd);
                    if (spark != 0) {
                        spark->y += 96.0f;
                        debris = spark->debris;
                        if (debris != 0) {
                            debris->vx = r->vx * 0.8f;
                            debris->vy = 7.822222f;
                            debris->vz = r->vz * 0.8f;
                            spark->x += D_800969AC * debris->vx;
                            spark->y += D_800969AC * debris->vy;
                            spark->z += D_800969AC * debris->vz;
                        }
                    }
                }
                if (!(prop->flags & D_8007F984)) {
                    func_80007AB0(snd, r);
                }
            }
        }
        r->vx += D_800880BC.x;
        r->vz += D_800880BC.z;
        r->pushX = D_800880BC.x;
        r->pushZ = D_800880BC.z;
        if ((D_80088118 = r->vx * r->vx + r->vz * r->vz) < 1529.679f) {
            func_80007AB8(r, 0x1E);
        } else if (r->flags & 2) {
            func_800476BC(func_80046738(r) > 0.0f ? 0x501 : 0x525);
        }
    }

    ready = 0;
    p = D_80090490;
    i = *p++;
    b = *p++;
    n2 = *p++;
    count = *p++;
    p += 4;
    prop = (Prop *)p;
    i += b;
    i += n2;
    prop += i;
    for (count--; count != -1; prop++, count--) {
        if (prop->flags & D_8007F988) {
            continue;
        }
        len = prop->x;
        reach = prop->z;
        dx = len - r->x;
        dz = reach - r->z;
        if (dx * r->vx + dz * r->vz < 0.0f) {
            continue;
        }
        dx = len - pos->x;
        len = prop->model->x1 * 0.9f;
        len += D_80095F9C;
        dz = reach - pos->z;
        if (D_8012C594 == 1) {
            len *= 1.2f;
        }
        len *= len;
        if (len <= dz * dz + dx * dx) {
            continue;
        }
        if (pos->y + D_8012C264->y * 1.5f > prop->y + prop->model->height) {
            continue;
        }
        if (!ready) {
            D_8007F87C[0].x = D_8012C264->x0;
            D_8007F87C[0].y = 0.0f;
            D_8007F87C[0].z = D_8012C264->z1;
            D_8007F87C[1].x = D_8012C264->x1;
            D_8007F87C[1].y = 0.0f;
            D_8007F87C[1].z = D_8012C264->z1;
            D_8007F87C[2].x = D_8012C264->x0;
            D_8007F87C[2].y = 0.0f;
            D_8007F87C[2].z = D_8012C264->z0;
            D_8007F87C[3].x = D_8012C264->x1;
            D_8007F87C[3].y = 0.0f;
            D_8007F87C[3].z = D_8012C264->z0;
            func_800433A4(&D_8012C2D4->unk3C, D_8007F8A8);
            ready = 1;
            func_80045808(D_8007F87C, D_8007F8A8, D_8007F880, 4);
        }
        if ((prop->flags & 1) || D_8012C594 == 1) {
            D_80088130[3].x = prop->model->x0 + prop->x;
            D_80088130[3].z = prop->model->z0 + prop->z;
            D_80088130[2].x = prop->model->x1 + prop->x;
            D_80088130[2].z = prop->model->z1 + prop->z;
        } else {
            s32 ang[3];

            ang[0] = 0;
            ang[1] = prop->rotY;
            ang[2] = 0;
            func_800433A4(ang, D_8007F8B8);
            D_80088130[3].x = prop->model->x0 * D_8007F8B8[0] + prop->model->y0 * D_8007F8B8[1] + prop->x;
            D_80088130[3].z = prop->model->x0 * D_8007F8B8[8] + prop->model->y0 * D_8007F8B8[9] + prop->z;
            D_80088130[2].x = prop->model->x1 * D_8007F8B8[0] + prop->model->y0 * D_8007F8B8[1] + prop->x;
            D_80088130[2].z = prop->model->x1 * D_8007F8B8[8] + prop->model->y0 * D_8007F8B8[9] + prop->z;
        }
        D_80088130[0].x = D_80088130[2].x - D_80088130[3].x;
        D_80088130[0].z = D_80088130[2].z - D_80088130[3].z;
        scale = func_80042A30(prop->model->x1 - prop->model->x0);
        D_80088130[0].x *= scale;
        D_80088130[0].z *= scale;
        hits = 0;
        n1 = -1;
        D_80088130[1].x = D_8012C2D4->x - D_80088130[3].x;
        D_80088130[1].z = D_8012C2D4->z - D_80088130[3].z;
        D_8008811C = scale;
        D_800880BC.x = 0.0f;
        D_800880BC.z = 0.0f;
        D_800880D4.x = 0.0f;
        D_800880D4.y = 0.0f;
        D_800880D4.z = 0.0f;
        D_800880E8 = -1.0f;
        D_800880E0 = D_80088130[0].z * D_80088130[1].x - D_80088130[0].x * D_80088130[1].z;
        for (i = 0; i < 2; i++) {
            c = &D_8007F880[i];
            D_80088130[1].x = c->x + pos->x - D_80088130[3].x;
            D_80088130[1].z = c->z + pos->z - D_80088130[3].z;
            D_800880E4 = D_80088130[0].z * D_80088130[1].x - D_80088130[0].x * D_80088130[1].z;
            if ((D_800880E4 < 0.0f) != (D_800880E0 < 0.0f)) {
                if (DOT <= 0.0f && D_8012C594 != 1) {
                    D_80088130[1].x = (c + 2)->x + pos->x - D_80088130[3].x;
                    D_80088130[1].z = (c + 2)->z + pos->z - D_80088130[3].z;
                    if (!(DOT >= 0.0f)) {
                        D_80088130[1].x = c->x + pos->x - D_80088130[2].x;
                        D_80088130[1].z = c->z + pos->z - D_80088130[2].z;
                        if (!(DOT >= 0.0f)) {
                            D_80088130[1].x = (c + 2)->x + pos->x - D_80088130[3].x;
                            D_80088130[1].z = (c + 2)->z + pos->z - D_80088130[3].z;
                            if (!(DOT <= 0.0f)) {
                                D_80088130[1].x = (c + 2)->x + pos->x - D_80088130[2].x;
                                D_80088130[1].z = (c + 2)->z + pos->z - D_80088130[2].z;
                            }
                        }
                        continue;
                    }
                }
                D_800880E4 = (D_800880E4 < 0.0f) ? -D_800880E4 : D_800880E4;
                if (D_800880E8 < D_800880E4) {
                    D_800880E8 = D_800880E4;
                    n1 = i;
                }
            }
        }
        if (n1 >= 0) {
            D_800880C8.x = r->vx + D_8007F880[n1].z * r->spinY + D_8007F880[n1].y * r->spinZ;
            D_800880E4 = (D_80088130[0].x * dz - D_80088130[0].z * dx) * D_8008811C;
            D_800880C8.z = r->vz - D_8007F880[n1].x * r->spinY - D_8007F880[n1].y * r->spinX;
            a = func_800426E8(D_800880C8.x, D_800880C8.z);
            b = func_800426E8(D_80088130[0].x, D_80088130[0].z);
            if (b - a < 0) {
                b -= 0x80000000;
            }
            D_80088130[1].x = func_8004239C(b + 0x40000000, &D_80088130[1].z);
            if (!((D_80088118 = D_800880C8.x * D_80088130[1].x + D_800880C8.z * D_80088130[1].z) > 0.0f)) {
                result = 8;
                hits++;
                if ((D_800880E4 < 0.0f) != (D_800880E8 < 0.0f)) {
                    D_800880E8 = (D_800880E8 < 0.0f) ? -D_800880E8 : D_800880E8;
                    t = D_800880E4;
                    if (t < 0.0f) {
                        t = -t;
                    }
                    D_800880E4 = t + D_800880E8;
                } else {
                    t = D_800880E8 - D_800880E4;
                    if (t < 0.0f) {
                        t = -t;
                    }
                    D_800880E4 = t;
                    reach = D_800880E8;
                    if (reach < 0.0f) {
                        reach = -reach;
                    }
                    D_800880E8 = reach;
                }
                D_800880B0.x = D_800880E8 * D_80088130[1].x;
                D_800880B0.z = D_800880E8 * D_80088130[1].z;
                D_800880EC = D_800880E8;
                if (r->flags & 2) {
                    spark = func_8002A558(&D_801EC9C4, D_80101F5C, D_8012C2D4);
                    if (spark != 0) {
                        spark->tag = (D_80101F5C << 16) | 0x8000;
                        spark->x = D_8007F880[n1].x + D_800880B0.x;
                        spark->y = D_8007F880[n1].y;
                        spark->z = D_8007F880[n1].z + D_800880B0.z;
                        debris = spark->debris;
                        if (debris != 0) {
                            debris->vx = r->vx * 0.9f;
                            debris->vy = r->vy * 0.9f;
                            debris->vz = r->vz * 0.9f;
                        }
                    }
                }
                D_800880F0 = D_80088130[1].x * 23.466667f;
                D_800880F4 = D_80088130[1].z * 23.466667f;
                D_80088130[1].x *= -D_80088118;
                D_80088130[1].z *= -D_80088118;
                len = sqrtf(D_800880C8.x * D_800880C8.x + D_800880C8.z * D_800880C8.z);
                D_80088118 = len * 0.0036525426f;
                if (D_80088118 > 1.0f) {
                    D_80088118 = 1.0f;
                }
                blend = (1.0f - D_80088118) * 0.25f + 0.15f;
                D_800880C8.x = (D_80088130[1].x + D_80088130[1].x + D_800880C8.x) * blend + D_800880F0;
                D_800880C8.z = (D_80088130[1].z + D_80088130[1].z + D_800880C8.z) * blend + D_800880F4;
                D_800880BC.x += D_800880C8.x;
                D_800880BC.z += D_800880C8.z;
                D_80088130[1].x = D_800880C8.x * D_80103AF0[0] + D_800880C8.z * D_80103AF0[8];
                D_80088130[1].y = D_800880C8.x * D_80103AF0[1] + D_800880C8.z * D_80103AF0[9];
                D_80088130[1].z = D_800880C8.x * D_80103AF0[2] + D_800880C8.z * D_80103AF0[10];
                D_800880D4.x += (D_80088130[1].y * D_8007F87C[n1].z - D_80088130[1].z * D_8007F87C[n1].y) * r->tyre->inertia * r->tyre->ix;
                D_80088118 = blend;
                D_800880D4.y += (D_80088130[1].x * D_8007F87C[n1].z - D_80088130[1].z * D_8007F87C[n1].x) * r->tyre->inertia * r->tyre->iy;
                D_800880D4.z += (D_80088130[1].x * D_8007F87C[n1].y - D_80088130[1].y * D_8007F87C[n1].x) * r->tyre->inertia * r->tyre->iz;
            }
        }
        n1 = -1;
        D_800880E8 = -1.0f;
        for (i = 2; i < 4; i++) {
            c = &D_8007F880[i];
            D_80088130[1].x = c->x + pos->x - D_80088130[3].x;
            D_80088130[1].z = c->z + pos->z - D_80088130[3].z;
            D_800880E4 = D_80088130[0].z * D_80088130[1].x - D_80088130[0].x * D_80088130[1].z;
            if ((D_800880E4 < 0.0f) != (D_800880E0 < 0.0f)) {
                if (DOT <= 0.0f) {
                    D_80088130[1].x = (&D_8007F880[i ^ 1])->x + pos->x - D_80088130[3].x;
                    D_80088130[1].z = (&D_8007F880[i ^ 1])->z + pos->z - D_80088130[3].z;
                    if (!(DOT >= 0.0f)) {
                        continue;
                    }
                } else {
                    D_80088130[1].x = c->x + pos->x - D_80088130[2].x;
                    D_80088130[1].z = c->z + pos->z - D_80088130[2].z;
                    if (DOT >= 0.0f) {
                        continue;
                    }
                    D_80088130[1].x = (c - 2)->x + pos->x - D_80088130[3].x;
                    D_80088130[1].z = (c - 2)->z + pos->z - D_80088130[3].z;
                    if (DOT <= 0.0f) {
                        continue;
                    }
                    D_80088130[1].x = (c - 2)->x + pos->x - D_80088130[2].x;
                    D_80088130[1].z = (c - 2)->z + pos->z - D_80088130[2].z;
                    if (DOT >= 0.0f) {
                        continue;
                    }
                }
                D_800880E4 = (D_800880E4 < 0.0f) ? -D_800880E4 : D_800880E4;
                if (D_800880E8 < D_800880E4) {
                    D_800880E8 = D_800880E4;
                    n1 = i;
                }
            }
        }
        if (n1 >= 0) {
            D_800880C8.x = r->vx + D_8007F880[n1].z * r->spinY + D_8007F880[n1].y * r->spinZ;
            D_800880E4 = (D_80088130[0].x * dz - D_80088130[0].z * dx) * D_8008811C;
            D_800880C8.z = r->vz - D_8007F880[n1].x * r->spinY - D_8007F880[n1].y * r->spinX;
            a = func_800426E8(D_800880C8.x, D_800880C8.z);
            b = func_800426E8(D_80088130[0].x, D_80088130[0].z);
            if (b - a < 0) {
                b -= 0x80000000;
            }
            D_80088130[3].x = func_8004239C(b + 0x40000000, &D_80088130[3].z);
            if (!((D_80088118 = D_800880C8.x * D_80088130[3].x + D_800880C8.z * D_80088130[3].z) > 0.0f)) {
                result = 0x200;
                hits++;
                if ((D_800880E4 < 0.0f) != (D_800880E8 < 0.0f)) {
                    D_800880E8 = (D_800880E8 < 0.0f) ? -D_800880E8 : D_800880E8;
                    t = D_800880E4;
                    if (t < 0.0f) {
                        t = -t;
                    }
                    D_800880E4 = t + D_800880E8;
                } else {
                    t = D_800880E8 - D_800880E4;
                    if (t < 0.0f) {
                        t = -t;
                    }
                    D_800880E4 = t;
                    reach = D_800880E8;
                    if (reach < 0.0f) {
                        reach = -reach;
                    }
                    D_800880E8 = reach;
                }
                if (D_800880E8 < D_800880EC) {
                    D_800880B0.x = D_800880E8 * D_80088130[3].x;
                    D_800880B0.z = D_800880E8 * D_80088130[3].z;
                }
                D_80088130[1].x = -D_80088118 * D_80088130[3].x;
                D_80088130[1].z = -D_80088118 * D_80088130[3].z;
                len = sqrtf(D_800880C8.x * D_800880C8.x + D_800880C8.z * D_800880C8.z);
                D_80088118 = len * 0.0036525426f;
                if (D_80088118 > 1.0f) {
                    D_80088118 = 1.0f;
                }
                blend2 = (1.0f - D_80088118) * 0.25f + 0.15f;
                D_800880C8.x = (D_80088130[1].x + D_80088130[1].x + D_800880C8.x) * blend2 + D_80088130[3].x * 23.466667f;
                D_800880C8.z = (D_80088130[1].z + D_80088130[1].z + D_800880C8.z) * blend2 + D_80088130[3].z * 23.466667f;
                D_800880BC.x += D_800880C8.x;
                D_800880BC.z += D_800880C8.z;
                D_80088130[3].x = D_800880C8.x * D_80103AF0[0] + D_800880C8.z * D_80103AF0[8];
                D_80088130[3].y = D_800880C8.x * D_80103AF0[1] + D_800880C8.z * D_80103AF0[9];
                D_80088130[3].z = D_800880C8.x * D_80103AF0[2] + D_800880C8.z * D_80103AF0[10];
                D_800880D4.x += (D_80088130[3].y * D_8007F87C[n1].z - D_80088130[3].z * D_8007F87C[n1].y) * r->tyre->inertia * r->tyre->ix;
                D_80088118 = blend2;
                D_800880D4.y += (D_80088130[3].x * D_8007F87C[n1].z - D_80088130[3].z * D_8007F87C[n1].x) * r->tyre->inertia * r->tyre->iy;
                D_800880D4.z += (D_80088130[3].x * D_8007F87C[n1].y - D_80088130[3].y * D_8007F87C[n1].x) * r->tyre->inertia * r->tyre->iz;
            }
        }
        if (hits != 0) {
            D_800880BC.x -= r->vx;
            D_800880BC.z -= r->vz;
            r->x += D_800880B0.x;
            r->z += D_800880B0.z;
            if (D_800880D4.y > 0.15f) {
                D_800880D4.y = 0.15f;
            } else if (D_800880D4.y < -0.15f) {
                D_800880D4.y = -0.15f;
            }
            r->spinX += D_800880D4.x * 0.15f;
            r->spinY += D_800880D4.y * 0.2f;
            r->spinZ += D_800880D4.z * 0.15f;
            if (r->flags & 2) {
                kind = prop->ident & D_8007F954;
                if ((u32)kind < 13) {
                    func_80018160(D_80086A30[kind], D_8012C2D4, 0xFF);
                }
            }
            r->vx += D_800880BC.x;
            r->vz += D_800880BC.z;
            r->pushX = D_800880BC.x;
            r->pushZ = D_800880BC.z;
            if (r->side < 0.5f) {
                dx = D_8009040C[r->node + 3].x;
                dz = D_8009040C[r->node + 3].z;
                r->spinY = -0.36f;
            } else {
                dx = D_80095780[r->node + 3].x;
                dz = D_80095780[r->node + 3].z;
                r->spinY = 0.36f;
            }
            a = func_80042868(dx - r->x, dz - r->z);
            D_800880E0 = r->speed * 0.33f + 31.288889f;
            r->vx = D_800880E0 * func_8004239C(a, &r->vz);
            r->vz = r->vz * D_800880E0;
            break;
        }
    }
    return result;
}
