/* Trackside object collisions. Keys: spark pieces and their motion tasks
 * use the same Obj/Task types as the objects; the task motion is written
 * through a float pointer (stores invalidate the scalar globals, so they are
 * reloaded); the per-kind tables are const (their loads may move above the
 * motion stores); `kind` also holds the lap byte and the count/angle in the
 * boxed-object path; the +/-0.5 rounding is an if/else with a store per arm. */
/* kmc-flags: -g */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_types.h"

#define NULL 0
typedef signed char s8;

typedef struct {
    float x, y, z;
} Vec3f;

typedef struct {
    float radius;
    float x0, y0, z0;
    float x1, y1, z1;
} Model;

typedef struct {
    float unk00;
    float x1;
    float y0;
    float z0;
    float x0;
    float y1;
    float z1;
} Bounds;


typedef struct Obj Obj;

typedef struct {
    s32 x, y, z;
} Rot;

typedef struct {
    u8 unk0[0xC];
    s32 timer;
    u8 unk10[0x14 - 0x10];
    Obj *obj;
    float motion[6];
    s32 color;
    s32 alpha;
} Task;

struct Obj {
    u8 unk0[4];
    Obj *next;
    s32 unk8;
    u8 unkC[0x14 - 0xC];
    u32 flags;
    u32 tag;
    s32 kind;
    s32 unk20;
    u8 unk24[0x30 - 0x24];
    Vec3f pos;
    Rot rot;
    s32 unk48;
    s32 unk4C;
    s32 unk50;
    Model *model;
    Task *task;
    s32 unk5C;
};

typedef struct {
    u8 unk0[0x1C];
    s32 kind;
} Skid;

typedef struct {
    u8 unk0[0x60];
    float grip;
} Tyre;

typedef struct {
    u8 unk0[0x40];
    s32 yaw;
} Camera;

typedef struct {
    u32 flags;
    s32 kind;
    u8 unk8[0x4C - 0x8];
    Skid *skid;
    u8 unk50[0x6C - 0x50];
    Tyre *tyre;
    Vec3f pos;
    Vec3f vel;
    Vec3f bump;
    u8 unk94[0x98 - 0x94];
    float yaw;
    u8 unk9C[0xF0 - 0x9C];
    float speed;
    u8 unkF4[0xF8 - 0xF4];
    s32 heading;
    u8 unkFC[0x2C0 - 0xFC];
    s32 boosted;
} Racer;

extern Obj *D_8015E68C;
extern s32 *D_80082784;
extern s32 D_80101F5C;
extern float D_80095F9C;
extern float *D_8007F8A8;
extern Vec3f *D_8007F87C;
extern Vec3f *D_8007F880;
extern float *D_80103AF0;
extern const float D_800871F8[];
extern const float D_80087228[];
extern const float D_80087138[];
extern const float D_80087168[];
extern u32 D_8007F988;
extern u32 D_8007F954;
extern u32 D_8007F95C;
extern u32 D_8007F96C;
extern u32 D_8007F970;
extern Bounds *D_8012C264;
extern Camera *D_8012C2D4;
extern float D_80103948;
extern float D_8010010C;
extern Vec3f D_80088130[4];
extern Vec3f D_800880BC;
extern float D_800880F0, D_800880F4;
extern float D_800880F8, D_800880FC, D_80088100, D_80088104;
extern float D_80088118, D_8008811C;
extern const s8 D_80086B08[];
extern const s32 D_80086AD0[];
extern const s32 D_80086AEC[];
extern const s32 D_80086AAC[];
extern const s32 D_80086A88[];
extern const s32 D_80086F34[];
extern const s32 D_80086FE0[];
extern const float D_80086E88[];
extern const float D_80086A64[];
extern s32 *D_8006CF50[];
extern s32 D_800907F0[];
extern s32 D_80105F64[];
extern s32 D_8009697C[];
extern s32 D_801EC91C;
extern s32 D_801EC9C4;
extern Vec3f *D_8006D460;
extern s32 D_8009042C;
extern s32 D_800969AC;
extern void func_800433A4(Rot *, float *);
extern void func_80045808(Vec3f *, float *, Vec3f *, s32);
extern float func_8004C3A0(Vec3f *, s32);
extern float func_8004C33C(Vec3f *, s32);
extern float func_8004C404(Vec3f *, s32);
extern float func_80042A30(float);
extern Skid *func_800408D0(Obj *);
extern void func_8004094C(Racer *, s32);
extern void func_80017F10(s32, Racer *, s32);
extern Obj *func_8002A558(s32 *, s32, Obj *);
extern void func_80004278(Obj *);
extern void func_80043ED0(Task *, void (*)(void));
extern Task *func_80043CF0(void (*)(void), s32);
extern void func_80046B78(Racer *);
extern float func_800421A8(s32, float *);
extern float func_80046888(void);
extern float func_80046738(void);
extern float func_8000D924(float *, float, float, float, float);
extern void func_80007AB0(Obj *, Racer *);
extern void func_80007AB8(Racer *, s32);
extern void func_8001A604(Racer *, s32, s32);
extern s32 func_80042868(float, float);
extern float func_8004239C(s32, float *);
extern void func_80047668(s32);
extern Obj *func_80044510(s32);
extern void func_80044894(Obj *);
extern void func_8004C658(Obj *);
extern s32 func_8003142C(Racer *);
extern void func_800475FC(s32, s32, float, s32);
extern void func_8004AC8C(void);
extern void func_80049B64(void);
extern void func_80049B44(void);

/* Collide the racer at `pos` with the trackside objects of this lap: boxed
   objects are tested in their own frame, the others against the car's
   footprint. A hit knocks the object away (or breaks it into pieces) and
   slows the racer. Returns 0x20 or 0x10 for the last hit, else 0. */
s32 func_8000DA7C(Racer *r, Vec3f *pos)
{
    s32 count;
    s32 ready;
    Obj *next;
    Obj *obj;
    Obj *o;
    Task *task;
    float *m;
    s32 *p;
    s32 *tmpl;
    s32 result;
    s32 kind;
    s32 n;
    s32 i;
    float dx, dz;
    float e;
    float hx;
    float rad;

    obj = D_8015E68C;
    count = D_80082784[D_80101F5C];
    ready = 0;
    result = 0;
    for (; count != 0 && obj != NULL; obj = next) {
        next = obj->next;
        kind = (obj->tag >> 16) & 0xFF;
        if (kind != D_80101F5C) {
            continue;
        }
        count--;
        if (obj->flags & 0x01000000) {
            continue;
        }
        dz = obj->pos.z - pos->z;
        dx = obj->pos.x - pos->x;
        rad = D_80095F9C + obj->model->radius;
        if (dz * dz + dx * dx >= rad * rad) {
            continue;
        }
        func_800433A4(&obj->rot, D_8007F8A8);
        if (obj->flags & D_8007F988) {
            D_8007F87C->x = pos->x - obj->pos.x + D_800871F8[r->kind] * D_80103AF0[2];
            D_8007F87C->y = pos->y - obj->pos.y + D_800871F8[r->kind] * D_80103AF0[6];
            D_8007F87C->z = pos->z - obj->pos.z + D_800871F8[r->kind] * D_80103AF0[10];
            e = D_80087138[r->kind];
            D_800880F0 = D_8007F87C->x * D_8007F8A8[0] + D_8007F87C->y * D_8007F8A8[4] + D_8007F87C->z * D_8007F8A8[8];
            if (!(D_800880F0 > obj->model->x1 + e || D_800880F0 < obj->model->x0 - e)) {
                D_800880F0 = D_8007F87C->x * D_8007F8A8[1] + D_8007F87C->y * D_8007F8A8[5] + D_8007F87C->z * D_8007F8A8[9];
                if (!(D_800880F0 > obj->model->y1 + e || D_800880F0 < obj->model->y0 - e)) {
                    D_800880F0 = D_8007F87C->x * D_8007F8A8[2] + D_8007F87C->y * D_8007F8A8[6] + D_8007F87C->z * D_8007F8A8[10];
                    if (D_800880F0 <= obj->model->z1 + e && D_800880F0 >= obj->model->z0 - e) {
                        goto hit;
                    }
                }
            }
            D_8007F87C->x = pos->x - obj->pos.x + D_80087228[r->kind] * D_80103AF0[2];
            D_8007F87C->y = pos->y - obj->pos.y + D_80087228[r->kind] * D_80103AF0[6];
            D_8007F87C->z = pos->z - obj->pos.z + D_80087228[r->kind] * D_80103AF0[10];
            e = D_80087168[r->kind];
            D_800880F0 = D_8007F87C->x * D_8007F8A8[0] + D_8007F87C->y * D_8007F8A8[4] + D_8007F87C->z * D_8007F8A8[8];
            if (D_800880F0 > obj->model->x1 + e || D_800880F0 < obj->model->x0 - e) {
                continue;
            }
            D_800880F0 = D_8007F87C->x * D_8007F8A8[1] + D_8007F87C->y * D_8007F8A8[5] + D_8007F87C->z * D_8007F8A8[9];
            if (D_800880F0 > obj->model->y1 + e || D_800880F0 < obj->model->y0 - e) {
                continue;
            }
            D_800880F0 = D_8007F87C->x * D_8007F8A8[2] + D_8007F87C->y * D_8007F8A8[6] + D_8007F87C->z * D_8007F8A8[10];
            if (D_800880F0 > obj->model->z1 + e || D_800880F0 < obj->model->z0 - e) {
                continue;
            }
        } else {
            D_8007F87C[0].x = obj->model->x0;
            D_8007F87C[0].y = obj->model->y0;
            D_8007F87C[0].z = obj->model->z0;
            D_8007F87C[1].x = obj->model->x1;
            D_8007F87C[1].y = obj->model->y0;
            D_8007F87C[1].z = obj->model->z0;
            D_8007F87C[2].x = obj->model->x1;
            D_8007F87C[2].y = obj->model->y0;
            D_8007F87C[2].z = obj->model->z1;
            D_8007F87C[3].x = obj->model->x0;
            D_8007F87C[3].y = obj->model->y0;
            D_8007F87C[3].z = obj->model->z1;
            D_8007F87C[4].x = obj->model->x0;
            D_8007F87C[4].y = obj->model->y1;
            D_8007F87C[4].z = obj->model->z0;
            D_8007F87C[5].x = obj->model->x1;
            D_8007F87C[5].y = obj->model->y1;
            D_8007F87C[5].z = obj->model->z0;
            D_8007F87C[6].x = obj->model->x1;
            D_8007F87C[6].y = obj->model->y1;
            D_8007F87C[6].z = obj->model->z1;
            D_8007F87C[7].x = obj->model->x0;
            D_8007F87C[7].y = obj->model->y1;
            D_8007F87C[7].z = obj->model->z1;
            func_80045808(D_8007F87C, D_8007F8A8, D_8007F880, 8);
            hx = func_8004C3A0(D_8007F880, 8);
            if (pos->y + D_8012C264->y0 > obj->pos.y + hx) {
                continue;
            }
            if (obj->pos.y - hx > pos->y + D_8012C264->y1) {
                continue;
            }
            hx = func_8004C33C(D_8007F880, 8);
            e = func_8004C404(D_8007F880, 8);
            if (!ready) {
                D_80088130[0].x = D_8012C264->x1 * 1.25f * D_80103948 + D_8012C264->z1 * 1.1f * D_8010010C;
                D_80088130[0].z = D_8012C264->x1 * 1.25f * -D_8010010C + D_8012C264->z1 * 1.1f * D_80103948;
                D_80088130[1].x = D_8012C264->x0 * 1.25f * D_80103948 + D_8012C264->z1 * 1.1f * D_8010010C;
                D_80088130[1].z = D_8012C264->x0 * 1.25f * -D_8010010C + D_8012C264->z1 * 1.1f * D_80103948;
                D_80088130[2].x = D_8012C264->x0 * 1.25f * D_80103948 + D_8012C264->z0 * 1.1f * D_8010010C;
                D_80088130[2].z = D_8012C264->x0 * 1.25f * -D_8010010C + D_8012C264->z0 * 1.1f * D_80103948;
                D_80088130[3].x = D_8012C264->x1 * 1.25f * D_80103948 + D_8012C264->z0 * 1.1f * D_8010010C;
                ready = 1;
                D_80088130[3].z = D_8012C264->x1 * 1.25f * -D_8010010C + D_8012C264->z0 * 1.1f * D_80103948;
            }
            D_800880F0 = dx - D_80088130[0].x;
            D_800880F4 = dz - D_80088130[0].z;
            D_800880F8 = D_80088130[1].x - D_80088130[0].x;
            D_800880FC = D_80088130[1].z - D_80088130[0].z;
            D_80088100 = D_80088130[3].x - D_80088130[0].x;
            D_80088104 = D_80088130[3].z - D_80088130[0].z;
            switch ((u32)(D_8012C2D4->yaw + 0x20000000) >> 30) {
            case 0:
                D_800880F0 += hx;
                D_800880F4 -= e;
                D_800880F8 += 2.0f * hx;
                D_80088104 -= 2.0f * e;
                break;
            case 1:
                D_800880F0 -= hx;
                D_800880F4 -= e;
                D_800880FC -= 2.0f * e;
                D_80088100 -= 2.0f * hx;
                break;
            case 2:
                D_800880F0 -= hx;
                D_800880F4 += e;
                D_800880F8 -= 2.0f * hx;
                D_80088104 += 2.0f * e;
                break;
            default:
                D_800880F0 += hx;
                D_800880F4 += e;
                D_800880FC += 2.0f * e;
                D_80088100 += 2.0f * hx;
                break;
            }
            D_80088118 = func_80042A30(D_80088104 * D_800880F8 - D_80088100 * D_800880FC);
            D_8008811C = (D_800880F4 * D_800880F8 - D_800880F0 * D_800880FC) * D_80088118;
            D_80088118 = D_80088118 * (D_80088104 * D_800880F0 - D_80088100 * D_800880F4);
            if (D_8008811C < 0.0f || D_80088118 < 0.0f || D_8008811C > 1.0f || D_80088118 > 1.0f) {
                D_800880F0 = dx - D_80088130[2].x;
                D_800880F4 = dz - D_80088130[2].z;
                D_800880F8 = D_80088130[3].x - D_80088130[2].x;
                D_800880FC = D_80088130[3].z - D_80088130[2].z;
                D_80088100 = D_80088130[1].x - D_80088130[2].x;
                D_80088104 = D_80088130[1].z - D_80088130[2].z;
                switch ((u32)(D_8012C2D4->yaw + 0x20000000) >> 30) {
                case 0:
                    D_800880F0 -= hx;
                    D_800880F4 += e;
                    D_800880F8 -= 2.0f * hx;
                    D_80088104 += 2.0f * e;
                    break;
                case 1:
                    D_800880F0 += hx;
                    D_800880F4 += e;
                    D_800880FC += 2.0f * e;
                    D_80088100 += 2.0f * hx;
                    break;
                case 2:
                    D_800880F0 += hx;
                    D_800880F4 -= e;
                    D_800880F8 += 2.0f * hx;
                    D_80088104 -= 2.0f * e;
                    break;
                default:
                    D_800880F0 -= hx;
                    D_800880F4 -= e;
                    D_800880FC -= 2.0f * e;
                    D_80088100 -= 2.0f * hx;
                    break;
                }
                D_80088118 = func_80042A30(D_80088104 * D_800880F8 - D_80088100 * D_800880FC);
                D_8008811C = (D_800880F4 * D_800880F8 - D_800880F0 * D_800880FC) * D_80088118;
                D_80088118 = D_80088118 * (D_80088104 * D_800880F0 - D_80088100 * D_800880F4);
                if (D_8008811C < 0.0f || D_80088118 < 0.0f || D_8008811C > 1.0f || D_80088118 > 1.0f) {
                    continue;
                }
            }
        }
    hit:
        kind = obj->kind & D_8007F954;
        if (obj->flags & D_8007F988) {
            if ((r->flags & 0x100000) && D_80086B08[kind] != 0) {
                r->skid = func_800408D0(obj);
                if (r->skid != NULL) {
                    r->skid->kind = 2;
                    func_8004094C(r, 2);
                    continue;
                }
            }
            func_80017F10(D_80086AD0[kind], r, 0xFF);
            result = 0x20;
            if (r->flags & 2) {
                o = func_8002A558(&D_801EC9C4, D_80101F5C, obj);
                if (o != NULL) {
                    o->tag = (D_80101F5C << 16) | 0x8000;
                    o->pos.x = r->pos.x + dx * 0.25f;
                    o->pos.y = r->pos.y;
                    o->pos.z = r->pos.z + dz * 0.25f;
                    task = o->task;
                    if (task != NULL) {
                        task->motion[0] = r->vel.x * 0.9f;
                        task->motion[1] = r->vel.y * 0.9f;
                        task->motion[2] = r->vel.z * 0.9f;
                    }
                }
            }
            if (obj->flags & 0x400000) {
                if (obj->flags & D_8007F970) {
                    func_80004278(obj);
                    obj->flags &= ~D_8007F970;
                }
                if ((obj->flags & D_8007F96C) && (task = obj->task) != NULL) {
                    func_80043ED0(task, func_8004AC8C);
                    task->timer = 0x2800;
                } else {
                    task = func_80043CF0(func_8004AC8C, 0x2800);
                    func_80046B78(r);
                }
                if (task != NULL) {
                    obj->task = task;
                    obj->flags |= D_8007F96C;
                    task->obj = obj;
                    m = task->motion;
                    D_800880F4 = func_800421A8(r->heading, &D_800880F0);
                    D_80088118 = func_80046888() * 0.5f;
                    if (D_80088118 < 0.0f) {
                        D_80088118 -= 0.5f;
                    } else {
                        D_80088118 += 0.5f;
                    }
                    D_80088118 = D_80088118 * 31.288889f;
                    D_8008811C = r->tyre->grip * 0.5f;
                    m[0] = r->vel.x * D_8008811C + D_800880F4 * 15.644444f + D_80088118 * D_800880F0;
                    m[1] = r->speed * 0.1f + 22.0f;
                    m[2] = r->vel.z * D_8008811C + D_800880F0 * 15.644444f + D_80088118 * D_800880F4;
                    if (kind == 1 && D_8009042C == 0) {
                        D_8006D460->x = r->vel.x * 0.5f + D_800880F4 * 15.644444f;
                        D_8006D460->y = m[1];
                        D_8006D460->z = r->vel.z * 0.5f + D_800880F0 * 15.644444f;
                        D_8009042C = kind;
                    }
                    m[3] = func_80046888() * 47721860.0f;
                    m[5] = 0.0f;
                    D_800880F8 = obj->pos.y - pos->y;
                    m[4] = 2.0f * func_8000D924(m, dx, D_800880F8, dz, obj->model->radius);
                    task->color = D_80086AEC[kind];
                    task->alpha = 0xFF;
                    obj->pos.x += D_800969AC * m[0];
                    obj->pos.y += D_800969AC * m[1];
                    obj->pos.z += D_800969AC * m[2];
                    func_80046B78(r);
                }
            } else {
                func_80007AB0(obj, r);
            }
            if (r->speed > 125.155556f) {
                D_8008811C = r->tyre->grip - 1.0f;
                D_80088118 = D_8008811C * 0.15f + 0.5f;
                D_800880BC.x = D_80088118 * r->vel.x;
                D_800880BC.z = D_80088118 * r->vel.z;
                D_80088118 = (r->yaw - obj->rot.y) * 8.381903e-08f;
                D_80088118 = (D_80088118 < 0.0f) ? -D_80088118 : D_80088118;
                if (!(obj->flags & 0x400000) || (r->boosted == 0 && !(D_80088118 < 25.0f))) {
                    D_80088118 = 0.03f - D_8008811C * 0.015f;
                    r->vel.y = D_80088118 * r->speed + 24.750002f;
                    kind = r->speed * 0.009131356f;
                    if (kind > 2) {
                        kind = 2;
                    } else if (kind <= 0) {
                        kind = 1;
                    }
                    func_8001A604(r, -kind, 2);
                }
            } else {
                kind = func_80042868(dx, dz);
                if (r->boosted != 0) {
                    D_80088118 = 0.15f;
                } else {
                    D_80088118 = 0.0f;
                }
                D_80088118 -= (r->tyre->grip - 1.0f) * 0.15f;
                D_800880BC.y = -(D_80088118 * r->speed + 31.288889f);
                D_800880BC.x = D_800880BC.y * func_8004239C(kind, &D_800880BC.z);
                D_800880BC.z *= D_800880BC.y;
            }
            D_800880BC.x -= r->vel.x;
            D_800880BC.z -= r->vel.z;
            r->vel.x += D_800880BC.x;
            r->vel.z += D_800880BC.z;
            r->bump.x = D_800880BC.x;
            r->bump.z = D_800880BC.z;
            if (!(obj->flags & 0x400000)) {
                D_80088118 = r->vel.x * r->vel.x + r->vel.z * r->vel.z;
                if (D_80088118 < 978.99457f) {
                    func_80007AB8(r, 30);
                }
            }
        } else if (obj->flags & 0x400000) {
            if (kind == 11 && (obj->flags & D_8007F95C)) {
                func_80047668(0x93);
            } else {
                func_80017F10(D_80086F34[kind], r, 0xFF);
            }
            p = D_8006CF50[kind];
            n = *p++;
            for (i = 0; i < n; i++) {
                tmpl = (s32 *)*p++;
                o = func_8002A558(tmpl, D_80101F5C, obj);
                if (o == NULL) {
                    continue;
                }
                if (tmpl == &D_801EC91C) {
                    o->unk5C = 0x60002090;
                }
                o->pos.y += 96.0f;
                if (r->flags & 0x100000) {
                    o->pos.y += 48.0f;
                }
                if (kind == 21) {
                    o->unk4C += 0x20;
                }
                if (kind == 30) {
                    o->unk4C += 0x20;
                }
                task = o->task;
                if (task == NULL) {
                    continue;
                }
                task->motion[0] = r->vel.x;
                task->motion[1] = 7.822222f;
                task->motion[2] = r->vel.z;
                if (i != 0) {
                    task->motion[0] += 2.0f * func_80046738() * 7.822222f;
                    task->motion[1] += func_80046738() * 7.822222f;
                    task->motion[2] += 2.0f * func_80046738() * 7.822222f;
                }
                o->pos.x += D_800969AC * 1.5f * task->motion[0];
                o->pos.y += D_800969AC * task->motion[1];
                o->pos.z += D_800969AC * 1.5f * task->motion[2];
            }
            for (i = *p++, n = *p++; i != 0; i--) {
                o = func_80044510(*p++);
                if (o == NULL) {
                    continue;
                }
                o->pos = obj->pos;
                o->rot = obj->rot;
                o->unk8 = obj->unk8;
                o->unk20 = obj->unk20;
                o->tag = obj->tag;
                o->unk48 = D_800907F0[n];
                o->unk4C = D_80105F64[n];
                o->unk50 = D_8009697C[n];
                if (kind == 21) {
                    o->unk4C += 0x20;
                }
                o->flags |= 0x01001000;
                func_80044894(o);
                D_80082784[D_80101F5C]++;
                task = func_80043CF0(func_80049B64, 0x2800);
                func_80046B78(r);
                if (task == NULL) {
                    continue;
                }
                o->task = task;
                o->flags |= D_8007F96C;
                task->obj = o;
                m = task->motion;
                D_800880F4 = func_800421A8(r->heading, &D_800880F0);
                D_80088118 = func_80046888();
                if (D_80088118 < 0.0f) {
                    D_80088118 = (D_80088118 * D_80088118 - 1.5f) * 7.822222f;
                } else {
                    D_80088118 = (1.5f - D_80088118 * D_80088118) * 7.822222f;
                }
                m[0] = r->vel.x + D_800880F4 * 15.644444f + D_80088118 * D_800880F0;
                m[1] = 33.0f;
                if (r->vel.y > 0.0f) {
                    m[1] = r->vel.y + 33.0f;
                }
                m[2] = r->vel.z + D_800880F0 * 15.644444f + D_80088118 * D_800880F4;
                m[3] = func_80046888() * 59652324.0f;
                m[4] = func_80046888() * 59652324.0f;
                m[5] = func_80046888() * 59652324.0f;
                if (i == 1) {
                    task->color = D_80086FE0[kind];
                    task->alpha = 0xFF;
                } else {
                    task->color = 0;
                    task->alpha = 0;
                }
                o->pos.x += D_800969AC * m[0];
                o->pos.y += D_800969AC * m[1];
                o->pos.z += D_800969AC * m[2];
            }
            D_80088118 = D_80086E88[kind] * (2.25f - r->tyre->grip);
            result = 0x10;
            if (r->boosted != 0) {
                D_80088118 *= 0.5f;
            }
            D_800880BC.x = r->vel.x * D_80088118;
            D_800880BC.y = r->vel.y * D_80088118;
            D_800880BC.z = r->vel.z * D_80088118;
            r->vel.x += D_800880BC.x;
            r->vel.y += D_800880BC.y;
            r->vel.z += D_800880BC.z;
            r->bump.x = D_800880BC.x;
            r->bump.y = D_800880BC.y;
            r->bump.z = D_800880BC.z;
            func_8004C658(obj);
        } else {
            if (r->flags & 2) {
                if (obj->flags & 0x800000) {
                    o = func_8002A558(&D_801EC9C4, D_80101F5C, obj);
                    if (o != NULL) {
                        o->tag = (D_80101F5C << 16) | 0x8000;
                        task = o->task;
                        if (task != NULL) {
                            task->motion[0] = r->vel.x * 0.9f;
                            task->motion[1] = r->vel.y * 0.9f;
                            task->motion[2] = r->vel.z * 0.9f;
                        }
                    }
                }
                func_800475FC(D_80086A88[kind], 0xFF, 1.0f, func_8003142C(r));
            }
            if ((obj->flags & D_8007F96C) && (task = obj->task) != NULL) {
                func_80043ED0(task, func_80049B44);
                task->timer = 0x2800;
            } else {
                task = func_80043CF0(func_80049B44, 0x2800);
            }
            if (task != NULL) {
                obj->task = task;
                obj->flags |= D_8007F96C;
                task->obj = obj;
                m = task->motion;
                D_800880F4 = func_800421A8(r->heading, &D_800880F0);
                m[0] = r->vel.x + D_800880F4 * 7.822222f;
                m[1] = r->speed * 0.25f + 11.0f;
                if (m[1] > 66.0f) {
                    m[1] = 66.0f;
                }
                m[2] = r->vel.z + D_800880F0 * 7.822222f;
                if (obj->flags & 0x800000) {
                    m[0] *= 0.6f;
                    m[1] *= 0.6f;
                    m[2] *= 0.6f;
                    if ((D_80088118 = func_80046888()) < 0.0f) {
                        D_80088118 -= 0.5f;
                    } else {
                        D_80088118 += 0.5f;
                    }
                    D_80088118 = D_80088118 * 31.288889f;
                } else {
                    D_80088118 = func_80046888() * 7.822222f;
                }
                m[0] += D_80088118 * D_800880F0;
                m[2] += D_80088118 * D_800880F4;
                m[3] = func_80046888() * 35791396.0f;
                m[5] = func_80046888() * 35791396.0f;
                D_800880F8 = (obj->pos.y - pos->y) * 0.25f;
                m[4] = func_8000D924(m, dx * 0.25f, D_800880F8, dz * 0.25f, obj->model->radius);
                task->color = D_80086AAC[kind];
                task->alpha = 0xFF;
                obj->pos.x += D_800969AC * m[0];
                obj->pos.y += D_800969AC * m[1];
                obj->pos.z += D_800969AC * m[2];
            }
            D_80088118 = D_80086A64[kind] * (2.25f - r->tyre->grip);
            result = 0x10;
            if (r->boosted != 0) {
                D_80088118 *= 0.5f;
            }
            D_800880BC.x = r->vel.x * D_80088118;
            D_800880BC.y = r->vel.y * D_80088118;
            D_800880BC.z = r->vel.z * D_80088118;
            r->vel.x += D_800880BC.x;
            r->vel.y += D_800880BC.y;
            r->vel.z += D_800880BC.z;
            r->bump.x = D_800880BC.x;
            r->bump.y = D_800880BC.y;
            r->bump.z = D_800880BC.z;
        }
    }
    return result;
}
