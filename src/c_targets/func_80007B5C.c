/* kmc-flags: -g */
/* OFFROAD_TRAILING_ZERO_PADDING */
/* Racer collision response. Matched in pass 56 (2026-12-08); drafts from
 * pass 28 on, history in notes/cmatch/m2c-g-sweep-20261012.md.
 * Forms with retail evidence:
 * - Progress check: `((d = a - b) < 0 ? -d : d) > 0x600`. Retail negates the
 *   difference (negu), and this form gives the loop the length that puts
 *   the table pointers in s5-s8 as in retail.
 * - The per-kind tables are const; each global store between the lookups
 *   makes CSE reload `kind` (retail's separate lw 4(sN)).
 * - inv holds the squared distance in the loop and again after it (f12);
 *   dist is the squared radius sum (f8) and r the squared length (f6).
 * - ey also carries D_8008808C.z into its clamp (f4, as ey elsewhere).
 * - The |v| + 0.1 clamps assign through cl in one statement, so the
 *   destination address is computed before the branch.
 * - The spark block writes D_80088130[0] directly; obj is the template
 *   object and then the spawned one (both a0, same object layout).
 * - Bump takes its vector through `v` so .x is read via a register. */
#include "offroad_types.h"

#define NULL 0

typedef struct {
    float x;
    float y;
    float z;
} Vec3f;

typedef struct {
    u8 unk0[0x60];
    float grip;
    float mass;
} Tyre;

typedef struct {
    u8 unk0[0x8];
    s32 owner;
    u8 unkC[0x30 - 0xC];
    float x;
    float y;
    float z;
    u8 unk3C[0x54 - 0x3C];
    float *radius;
} RacerModel;

typedef struct {
    u8 unk0[0x1C];
    s32 kind;
} Skid;

typedef struct {
    u8 unk0[0x14];
    u32 flags;
} Player;

typedef struct {
    u32 flags;
    s32 kind;
    s32 frame;
    u8 unkC[0x10 - 0xC];
    RacerModel *model;
    u8 unk14[0x4C - 0x14];
    Skid *skid;
    u8 unk50[0x54 - 0x50];
    s32 progress;
    u8 unk58[0x6C - 0x58];
    Tyre *tyre;
    Vec3f pos;
    Vec3f vel;
    Vec3f bump;
    u8 unk94[0x98 - 0x94];
    float yaw;
    u8 unk9C[0xA4 - 0x9C];
    float spin;
    u8 unkA8[0xF0 - 0xA8];
    float speed;
    u8 unkF4[0xF8 - 0xF4];
    s32 heading;
    u8 unkFC[0x2C0 - 0xFC];
    s32 boosted;
    u8 unk2C4[0x2E8 - 0x2C4];
    float noseX;
    float noseY;
    float noseZ;
} Racer; /* 0x2F4 bytes */

extern Racer gRacers[];
extern s32 gNumRacers;
extern float gCollRadius;
extern float (*gCollRacerMtx)[4];
extern float (*gRacerMatrices)[3][4];
extern const float D_800871F8[];
extern const float D_80087228[];
extern const float D_80087138[];
extern const float D_80087168[];
extern Vec3f D_80088080;
extern Vec3f D_8008808C;
extern Vec3f D_800880BC;
extern Vec3f D_800880C8;
extern float D_800880E0;
extern float D_800880F0, D_800880F4, D_800880F8, D_800880FC;
extern Vec3f D_80088130[4];
extern float D_8006D17C;
extern s32 D_80086A00[];
extern s32 D_80086A08[];
extern Player *gCameraTargets[];
extern u32 D_8007F974;
extern s32 gNumPlayers;
extern RacerModel *gCollObj;
extern float gPhysicsStep;
extern float gCollYawCos;
extern float gCollYawSin;
extern float sqrtf(float);
extern float FloatRecipSafe(float);
extern Skid *ObjCloneAttached(RacerModel *);
extern void RacerAttachWheelObj(Racer *, s32);
extern s32 RacerHitInline(Racer *, Racer *);
extern void SoundPlayAtPlayerBody(s32, RacerModel *, s32);
extern void SoundPlayAtRacer(s32, Racer *, s32);
extern void RumbleRacerCollide(Racer *, float);
extern RacerModel *ParticleSpawnAt(RacerModel *, Vec3f *);
extern float AngleSinCos(s32, float *);
extern s32 MathAngleFromFloat(float *);

static __inline__ void Bump(Racer *r, Vec3f *d)
{
    r->bump.x = d->x;
    r->bump.y = d->y;
    r->bump.z = d->z;
    r->vel.x += d->x;
    r->vel.y += d->y;
    r->vel.z += d->z;
}

/* Collide racer `self` (about to move to `pos`) with the other racers. */
s32 RacerCollideRacers(Racer *self, Vec3f *pos)
{
    float rv;
    Racer *other;
    Vec3f *v;
    float md;
    float cl;
    float sm;
    float mi;
    float (*m)[4];
    s32 i;
    u32 hit;
    s32 d;
    s32 n;
    s32 j;
    u32 f;
    u32 g;
    float dx;
    float dy;
    float dz;
    float dist;
    float r;
    float fs;
    float rs;
    float fo;
    float ro;
    float mid;
    float a;
    float nx, nz, vx, vz;
    float ex;
    float ey;
    float dv;
    float inv;
    float s;
    float c;
    Skid *skid;
    RacerModel *obj;

    if (self->flags & 0x80) {
        self->flags &= ~0x80;
        return 0;
    }
    hit = 0;
    for (i = 0; i < gNumRacers; i++) {
        other = &gRacers[i];
        if (other == self) {
            continue;
        }
        other->flags &= ~0x04000000;
        if (((d = other->progress - self->progress) < 0 ? -d : d) > 0x600) {
            continue;
        }
        D_80088080.x = dx = other->pos.x - pos->x;
        D_80088080.z = dz = other->pos.z - pos->z;
        inv = dx * dx + dz * dz;
        if (inv > 331776.0f) {
            continue;
        }
        D_80088080.y = dy = other->pos.y - pos->y;
        r = gCollRadius + *other->model->radius;
        inv += dy * dy;
        if (inv > r * r) {
            continue;
        }
        D_80088130[0].x = nx = other->noseX - self->noseX;
        D_80088130[0].z = nz = other->noseZ - self->noseZ;
        D_800880C8.x = vx = other->vel.x - self->vel.x;
        D_800880C8.z = vz = other->vel.z - self->vel.z;
        a = nx * vx + nz * vz;
        if (a > 0.0f) {
            continue;
        }
        m = gRacerMatrices[other->frame];
        D_800880F0 = fs = D_80087138[self->kind];
        D_800880F4 = rs = D_80087168[self->kind];
        r = D_800871F8[self->kind];
        D_800880F8 = fo = D_80087138[other->kind];
        D_800880FC = ro = D_80087168[other->kind];
        D_80088130[0].x = r * gCollRacerMtx[0][2];
        D_80088130[0].y = r * gCollRacerMtx[1][2];
        D_80088130[0].z = r * gCollRacerMtx[2][2];
        r = D_80087228[other->kind];
        D_80088130[3].x = dx + r * m[0][2];
        D_80088130[3].y = dy + r * m[1][2];
        D_80088130[3].z = dz + r * m[2][2];
        ex = D_80088130[3].x - D_80088130[0].x;
        ey = D_80088130[3].y - D_80088130[0].y;
        dv = D_80088130[3].z - D_80088130[0].z;
        dist = fs + ro;
        dist *= dist;
        r = ex * ex + ey * ey + dv * dv;
        if (r < dist) {
            hit = 2;
            break;
        }
        r = D_800871F8[other->kind];
        D_80088130[2].x = dx + r * m[0][2];
        D_80088130[2].y = dy + r * m[1][2];
        D_80088130[2].z = dz + r * m[2][2];
        ex = D_80088130[2].x - D_80088130[0].x;
        ey = D_80088130[2].y - D_80088130[0].y;
        dv = D_80088130[2].z - D_80088130[0].z;
        dist = fs + fo;
        dist *= dist;
        r = ex * ex + ey * ey + dv * dv;
        if (r < dist) {
            hit = 1;
            break;
        }
        r = D_80087228[self->kind];
        D_80088130[1].x = r * gCollRacerMtx[0][2];
        D_80088130[1].y = r * gCollRacerMtx[1][2];
        D_80088130[1].z = r * gCollRacerMtx[2][2];
        ex = D_80088130[2].x - D_80088130[1].x;
        ey = D_80088130[2].y - D_80088130[1].y;
        dv = D_80088130[2].z - D_80088130[1].z;
        dist = rs + fo;
        dist *= dist;
        r = ex * ex + ey * ey + dv * dv;
        if (r < dist) {
            hit = 3;
            break;
        }
        ex = D_80088130[3].x - D_80088130[1].x;
        ey = D_80088130[3].y - D_80088130[1].y;
        dv = D_80088130[3].z - D_80088130[1].z;
        dist = rs + ro;
        dist *= dist;
        r = ex * ex + ey * ey + dv * dv;
        if (r < dist) {
            hit = 4;
            break;
        }
        D_800880F0 = mid = (fs + rs) * 0.5f;
        D_80088130[0].x = (D_80088130[1].x + D_80088130[0].x) * 0.5f;
        D_80088130[0].y = (D_80088130[1].y + D_80088130[0].y) * 0.5f;
        D_80088130[0].z = (D_80088130[1].z + D_80088130[0].z) * 0.5f;
        ex = D_80088130[3].x - D_80088130[0].x;
        ey = D_80088130[3].y - D_80088130[0].y;
        dv = D_80088130[3].z - D_80088130[0].z;
        dist = mid + fo;
        dist *= dist;
        r = ex * ex + ey * ey + dv * dv;
        if (r < dist) {
            hit = 3;
            break;
        }
        ex = D_80088130[2].x - D_80088130[0].x;
        ey = D_80088130[2].y - D_80088130[0].y;
        dv = D_80088130[2].z - D_80088130[0].z;
        dist = mid + ro;
        dist *= dist;
        r = ex * ex + ey * ey + dv * dv;
        if (r < dist) {
            hit = 2;
            break;
        }
    }
    if (hit != 0) {
        other->flags |= 0x80;
        rv = self->speed - other->speed;
        r = -D_80088080.y;
        if ((rv < 0.0f ? -rv : rv) < 7.822222f) {
            r = 0.0f;
        }
        f = other->flags;
        if (f & 0x100000) {
            r -= 144.0f;
        }
        g = self->flags;
        if (g & 0x100000) {
            r += 144.0f;
        }
        if (f & 0x200000) {
            r += 112.0f;
        }
        if (g & 0x200000) {
            r -= 112.0f;
        }
        if (r >= 128.0f) {
            if (other->boosted == 0) {
                if (!(f & 0x04000000)) {
                    D_800880BC.x = other->vel.x * 0.85f - other->vel.x;
                    D_800880BC.z = other->vel.z * 0.85f - other->vel.z;
                    if (other->vel.y > 0.0f) {
                        D_800880BC.y = other->vel.y * 0.85f - other->vel.y;
                    } else {
                        D_800880BC.y = 0.0f;
                    }
                    v = &D_800880BC;
                    Bump(other, v);
                }
                other->vel.y -= self->speed * 0.05f + self->tyre->mass * FloatRecipSafe(other->tyre->mass) * D_8006D17C;
                other->flags |= 0x04000000;
            }
            if (!(self->flags & 0x02000000)) {
                if ((self->flags & 0x100008) != 0x100000) {
                    self->vel.x *= 0.95f;
                    self->vel.z *= 0.95f;
                } else {
                    self->vel.x *= 1.1f;
                    self->vel.z *= 1.1f;
                }
                skid = self->skid = ObjCloneAttached(other->model);
                if (skid != NULL) {
                    if (self->flags & 0x100000) {
                        skid->kind = 2;
                    }
                    RacerAttachWheelObj(self, self->skid->kind);
                    if (other->flags & 2) {
                        SoundPlayAtPlayerBody(D_80086A00[RacerHitInline(other, self)], other->model, 0xFF);
                    } else if (self->flags & 2) {
                        SoundPlayAtPlayerBody(D_80086A00[RacerHitInline(other, self)], self->model, 0xFF);
                    }
                }
            }
            return 0x80;
        }
        if (r <= -128.0f) {
            if (self->boosted == 0) {
                if (!(g & 0x04000000)) {
                    D_800880BC.x = self->vel.x * 0.85f - self->vel.x;
                    D_800880BC.z = self->vel.z * 0.85f - self->vel.z;
                    if (self->vel.y > 0.0f) {
                        D_800880BC.y = self->vel.y * 0.85f - self->vel.y;
                    } else {
                        D_800880BC.y = 0.0f;
                    }
                    v = &D_800880BC;
                    Bump(self, v);
                }
                self->vel.y -= other->speed * 0.05f + other->tyre->mass * FloatRecipSafe(self->tyre->mass) * D_8006D17C;
                self->flags |= 0x04000000;
            }
            if (!(other->flags & 0x02000000)) {
                if ((other->flags & 0x100008) != 0x100000) {
                    other->vel.x *= 0.95f;
                    other->vel.z *= 0.95f;
                } else {
                    other->vel.x *= 1.1f;
                    other->vel.z *= 1.1f;
                }
                skid = other->skid = ObjCloneAttached(self->model);
                if (skid != NULL) {
                    if (other->flags & 0x100000) {
                        skid->kind = 2;
                    }
                    RacerAttachWheelObj(other, other->skid->kind);
                    if (other->flags & 2) {
                        SoundPlayAtPlayerBody(D_80086A00[RacerHitInline(self, other)], other->model, 0xFF);
                    } else if (self->flags & 2) {
                        SoundPlayAtPlayerBody(D_80086A00[RacerHitInline(self, other)], self->model, 0xFF);
                    }
                }
            }
            return 0x100;
        }
        if (g & 0x06000000) {
            j = 0x100;
            if (g & 0x02000000) {
                j = 0x80;
            }
            return j;
        }
        D_800880C8.y = sm = other->vel.y - self->vel.y;
        a = sqrtf(D_800880C8.x * D_800880C8.x + sm * sm + D_800880C8.z * D_800880C8.z);
        D_800880E0 = a * 0.0036525426f;
        if (D_800880E0 > 1.0f) {
            D_800880E0 = 1.0f;
        }
        n = D_800880E0 * 9.0f;
        if (other->flags & 2) {
            SoundPlayAtRacer(D_80086A08[n], other, 0xFF);
        } else {
            SoundPlayAtRacer(D_80086A08[n], self, 0xFF);
        }
        RumbleRacerCollide(self, D_800880E0);
        RumbleRacerCollide(other, D_800880E0);
        if ((self->flags | other->flags) & 2) {
            D_80088130[0].x = self->vel.x;
            D_80088130[0].y = self->vel.y;
            D_80088130[0].z = self->vel.z;
            if (self->progress <= other->progress) {
                obj = other->model;
                D_80088130[0].x += D_800880C8.x * 0.2f;
                D_80088130[0].y += D_800880C8.y * 0.2f;
                D_80088130[0].z += D_800880C8.z * 0.2f;
            } else {
                obj = gCollObj;
                D_80088130[0].x += D_800880C8.x * 0.8f;
                D_80088130[0].y += D_800880C8.y * 0.8f;
                D_80088130[0].z += D_800880C8.z * 0.8f;
            }
            obj = ParticleSpawnAt(obj, &D_80088130[0]);
            if (obj != NULL) {
                obj->x = pos->x + D_80088080.x * 0.5f;
                obj->y = pos->y + D_80088080.y * 0.5f;
                obj->z = pos->z + D_80088080.z * 0.5f;
                if ((obj->owner != (s32)gCameraTargets[0] && (gCameraTargets[0]->flags & D_8007F974)) || gNumPlayers == 2) {
                    obj->x += gCollRacerMtx[0][2] * 256.0f;
                    obj->y += gCollRacerMtx[1][2] * 256.0f;
                    obj->z += gCollRacerMtx[2][2] * 256.0f;
                }
            }
        }
        D_80088080.x = other->pos.x - self->pos.x;
        D_80088080.y = other->pos.y - self->pos.y;
        D_80088080.z = other->pos.z - self->pos.z;
        inv = D_80088080.x * D_80088080.x + D_80088080.y * D_80088080.y + D_80088080.z * D_80088080.z;
        inv = FloatRecipSafe(sqrtf(inv));
        D_80088080.x *= inv;
        D_80088080.y *= inv;
        D_80088080.z *= inv;
        a = FloatRecipSafe(a);
        D_800880C8.x *= a;
        D_800880C8.y *= a;
        D_800880C8.z *= a;
        D_800880F0 = self->speed + other->speed;
        if (!(other->flags & 0x20)) {
            D_80088130[0].x = AngleSinCos(self->heading, &D_80088130[0].z);
            D_80088130[2].x = AngleSinCos(MathAngleFromFloat(&other->yaw), &D_80088130[2].z);
            r = D_80088130[0].x * D_80088130[2].x + D_80088130[0].z * D_80088130[2].z;
            if (r < 0.0f) {
                a = (r + 1.0f) * 0.3926991f;
            } else {
                a = (1.0f - r) * 0.3926991f;
            }
            if (D_80088130[2].z * D_80088130[0].x - D_80088130[2].x * D_80088130[0].z < 0.0f) {
                a = -a;
            }
            a *= self->tyre->grip * self->speed * FloatRecipSafe(other->tyre->grip * D_800880F0);
            if (other->boosted != 0) {
                a *= 0.5f;
            }
            if (self->boosted != 0) {
                a *= 1.5f;
            }
            switch (hit) {
            case 1:
                other->spin += a;
                break;
            case 3:
                other->spin += a;
                break;
            case 2:
            case 4:
                other->spin -= a;
                break;
            }
            if (other->spin > 0.18f) {
                other->spin = 0.18f;
            } else if (other->spin < -0.18f) {
                other->spin = -0.18f;
            }
            other->yaw += gPhysicsStep * other->spin * 6.8356525e8f;
        }
        if (!(self->flags & 0x20)) {
            D_80088130[0].x = AngleSinCos(other->heading, &D_80088130[0].z);
            D_80088130[2].x = AngleSinCos(MathAngleFromFloat(&self->yaw), &D_80088130[2].z);
            r = D_80088130[0].x * D_80088130[2].x + D_80088130[0].z * D_80088130[2].z;
            if (r < 0.0f) {
                a = (r + 1.0f) * 0.3926991f;
            } else {
                a = (1.0f - r) * 0.3926991f;
            }
            if (D_80088130[2].z * D_80088130[0].x - D_80088130[2].x * D_80088130[0].z < 0.0f) {
                a = -a;
            }
            a *= other->tyre->grip * other->speed * FloatRecipSafe(self->tyre->grip * D_800880F0);
            if (self->boosted != 0) {
                a *= 0.5f;
            }
            if (other->boosted != 0) {
                a *= 1.5f;
            }
            switch (hit) {
            case 1:
                self->spin += a;
                break;
            case 3:
                self->spin += a;
                break;
            case 2:
            case 4:
                self->spin -= a;
                break;
            }
            if (self->spin > 0.18f) {
                self->spin = 0.18f;
            } else if (self->spin < -0.18f) {
                self->spin = -0.18f;
            }
            self->yaw += gPhysicsStep * self->spin * 6.8356525e8f;
        }
        D_80088130[1].x = self->vel.x;
        D_80088130[1].y = self->vel.y;
        D_80088130[1].z = self->vel.z;
        mi = FloatRecipSafe(self->tyre->mass + other->tyre->mass);
        md = self->tyre->mass - other->tyre->mass;
        D_8008808C.y = 0.2f;
        D_8008808C.x = D_80088080.x * 0.6f * D_800880C8.x;
        D_8008808C.z = D_80088080.z * 0.6f * D_800880C8.z;
        D_80088130[0].x = (gCollYawCos * D_8008808C.x - gCollYawSin * D_8008808C.z) * 1.75f;
        D_80088130[0].z = gCollYawSin * D_8008808C.x + gCollYawCos * D_8008808C.z;
        D_8008808C.x = a = gCollYawCos * D_80088130[0].x + gCollYawSin * D_80088130[0].z;
        D_8008808C.z = gCollYawCos * D_80088130[0].z - gCollYawSin * D_80088130[0].x;
        D_8008808C.x = cl = a < 0.0f ? -a + 0.1f : a + 0.1f;
        if (cl > 1.0f) {
            D_8008808C.x = 1.0f;
        }
        ey = D_8008808C.z;
        D_8008808C.z = cl = ey < 0.0f ? -ey + 0.1f : ey + 0.1f;
        if (cl > 1.0f) {
            D_8008808C.z = 1.0f;
        }
        D_800880BC.x = (self->vel.x * md + 2.0f * other->tyre->mass * other->vel.x) * mi * D_8008808C.x;
        D_800880BC.y = (self->vel.y * md + 2.0f * other->tyre->mass * other->vel.y) * mi * D_8008808C.y;
        D_800880BC.z = (self->vel.z * md + 2.0f * other->tyre->mass * other->vel.z) * mi * D_8008808C.z;
        D_800880BC.x += self->vel.x * (1.0f - D_8008808C.x);
        D_800880BC.y += self->vel.y * (1.0f - D_8008808C.y);
        D_800880BC.z += self->vel.z * (1.0f - D_8008808C.z);
        D_800880BC.x -= D_80088080.x * 7.822222f;
        D_800880BC.z -= D_80088080.z * 7.822222f;
        D_800880BC.x -= self->vel.x;
        D_800880BC.y -= self->vel.y;
        D_800880BC.z -= self->vel.z;
        self->vel.x += D_800880BC.x;
        self->vel.y += D_800880BC.y;
        self->vel.z += D_800880BC.z;
        self->bump.x = D_800880BC.x;
        self->bump.y = D_800880BC.y;
        self->bump.z = D_800880BC.z;
        md = -md;
        c = AngleSinCos(MathAngleFromFloat(&other->yaw), &s);
        D_8008808C.x = D_80088080.x * 0.6f * D_800880C8.x;
        D_8008808C.z = D_80088080.z * 0.6f * D_800880C8.z;
        D_80088130[0].x = (s * D_8008808C.x - c * D_8008808C.z) * 1.75f;
        D_80088130[0].z = c * D_8008808C.x + s * D_8008808C.z;
        D_8008808C.x = s * D_80088130[0].x + c * D_80088130[0].z;
        D_8008808C.z = s * D_80088130[0].z - c * D_80088130[0].x;
        D_8008808C.x = cl = D_8008808C.x < 0.0f ? -D_8008808C.x + 0.1f : D_8008808C.x + 0.1f;
        if (cl > 1.0f) {
            D_8008808C.x = 1.0f;
        }
        ey = D_8008808C.z;
        D_8008808C.z = cl = ey < 0.0f ? -ey + 0.1f : ey + 0.1f;
        if (cl > 1.0f) {
            D_8008808C.z = 1.0f;
        }
        D_800880BC.x = (other->vel.x * md + 2.0f * self->tyre->mass * D_80088130[1].x) * mi * D_8008808C.x;
        D_800880BC.y = (other->vel.y * md + 2.0f * self->tyre->mass * D_80088130[1].y) * mi * D_8008808C.y;
        D_800880BC.z = (other->vel.z * md + 2.0f * self->tyre->mass * D_80088130[1].z) * mi * D_8008808C.z;
        D_800880BC.x += other->vel.x * (1.0f - D_8008808C.x);
        D_800880BC.y += other->vel.y * (1.0f - D_8008808C.y);
        D_800880BC.z += other->vel.z * (1.0f - D_8008808C.z);
        D_800880BC.x += D_80088080.x * 7.822222f;
        D_800880BC.z += D_80088080.z * 7.822222f;
        D_800880BC.x -= other->vel.x;
        D_800880BC.y -= other->vel.y;
        D_800880BC.z -= other->vel.z;
        other->vel.x += D_800880BC.x;
        other->vel.y += D_800880BC.y;
        other->vel.z += D_800880BC.z;
        other->bump.x = D_800880BC.x;
        other->bump.y = D_800880BC.y;
        other->bump.z = D_800880BC.z;
        self->pos.x = self->pos.x * 0.6f + pos->x * 0.4f;
        self->pos.y = self->pos.y * 0.6f + pos->y * 0.4f;
        self->pos.z = self->pos.z * 0.6f + pos->z * 0.4f;
        return 1;
    }
    return 0;
}
