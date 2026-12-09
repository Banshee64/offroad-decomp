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
 * - ey also carries gCollRacerAxisWeight.z into its clamp (f4, as ey elsewhere).
 * - The |v| + 0.1 clamps assign through cl in one statement, so the
 *   destination address is computed before the branch.
 * - The spark block writes gCollPoints[0] directly; obj is the template
 *   object and then the spawned one (both a0, same object layout).
 * - Bump takes its vector through `v` so .x is read via a register. */
#include "offroad_racer.h"

#define NULL 0

struct RacerParams {
    u8 unk0[0x60];
    float grip;
    float mass;
};

struct RacerBody {
    u8 unk0[0x8];
    s32 owner;
    u8 unkC[0x30 - 0xC];
    float x;
    float y;
    float z;
    u8 unk3C[0x54 - 0x3C];
    float *radius;
};
typedef struct RacerBody RacerBody;

struct RacerWheelObj {
    u8 unk0[0x1C];
    s32 kind;
};
typedef struct RacerWheelObj RacerWheelObj;

typedef struct {
    u8 unk0[0x14];
    u32 flags;
} Player;

extern Racer gRacers[];
extern s32 gNumRacers;
extern float gCollRadius;
extern float (*gCollRacerMtx)[4];
extern float (*gRacerMatrices)[3][4];
extern const float gTruckFrontSphereZ[];
extern const float gTruckRearSphereZ[];
extern const float gTruckFrontRadius[];
extern const float gTruckRearRadius[];
extern RacerVec3 gCollRacerDelta;
extern RacerVec3 gCollRacerAxisWeight;
extern RacerVec3 gCollVelDelta;
extern RacerVec3 gCollRelVel;
extern float gCollTmp0;
extern float gCollTmp4, gCollTmp5, gCollTmp6, gCollTmp7;
extern RacerVec3 gCollPoints[4];
extern float gGravity;
extern s32 gRacerHitSounds[];
extern s32 gRacerImpactSounds[];
extern Player *gCameraTargets[];
extern u32 gObjFlagCameraSettled;
extern s32 gNumPlayers;
extern RacerBody *gCollObj;
extern float gPhysicsStep;
extern float gCollYawCos;
extern float gCollYawSin;
extern float sqrtf(float);
extern float FloatRecipSafe(float);
extern RacerWheelObj *ObjCloneAttached(RacerBody *);
extern void RacerAttachWheelObj(Racer *, s32);
extern s32 RacerHitInline(Racer *, Racer *);
extern void SoundPlayAtPlayerBody(s32, RacerBody *, s32);
extern void SoundPlayAtRacer(s32, Racer *, s32);
extern void RumbleRacerCollide(Racer *, float);
extern RacerBody *ParticleSpawnAt(RacerBody *, RacerVec3 *);
extern float AngleSinCos(s32, float *);
extern s32 MathAngleFromFloat(float *);

static __inline__ void Bump(Racer *r, RacerVec3 *d)
{
    r->accel.x = d->x;
    r->accel.y = d->y;
    r->accel.z = d->z;
    r->vel.x += d->x;
    r->vel.y += d->y;
    r->vel.z += d->z;
}

/* Collide racer `self` (about to move to `pos`) with the other racers. */
s32 RacerCollideRacers(Racer *self, RacerVec3 *pos)
{
    float rv;
    Racer *other;
    RacerVec3 *v;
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
    RacerWheelObj *skid;
    RacerBody *obj;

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
        gCollRacerDelta.x = dx = other->pos.x - pos->x;
        gCollRacerDelta.z = dz = other->pos.z - pos->z;
        inv = dx * dx + dz * dz;
        if (inv > 331776.0f) {
            continue;
        }
        gCollRacerDelta.y = dy = other->pos.y - pos->y;
        r = gCollRadius + *other->body->radius;
        inv += dy * dy;
        if (inv > r * r) {
            continue;
        }
        gCollPoints[0].x = nx = other->prevPos.x - self->prevPos.x;
        gCollPoints[0].z = nz = other->prevPos.z - self->prevPos.z;
        gCollRelVel.x = vx = other->vel.x - self->vel.x;
        gCollRelVel.z = vz = other->vel.z - self->vel.z;
        a = nx * vx + nz * vz;
        if (a > 0.0f) {
            continue;
        }
        m = gRacerMatrices[other->index];
        gCollTmp4 = fs = gTruckFrontRadius[self->truck];
        gCollTmp5 = rs = gTruckRearRadius[self->truck];
        r = gTruckFrontSphereZ[self->truck];
        gCollTmp6 = fo = gTruckFrontRadius[other->truck];
        gCollTmp7 = ro = gTruckRearRadius[other->truck];
        gCollPoints[0].x = r * gCollRacerMtx[0][2];
        gCollPoints[0].y = r * gCollRacerMtx[1][2];
        gCollPoints[0].z = r * gCollRacerMtx[2][2];
        r = gTruckRearSphereZ[other->truck];
        gCollPoints[3].x = dx + r * m[0][2];
        gCollPoints[3].y = dy + r * m[1][2];
        gCollPoints[3].z = dz + r * m[2][2];
        ex = gCollPoints[3].x - gCollPoints[0].x;
        ey = gCollPoints[3].y - gCollPoints[0].y;
        dv = gCollPoints[3].z - gCollPoints[0].z;
        dist = fs + ro;
        dist *= dist;
        r = ex * ex + ey * ey + dv * dv;
        if (r < dist) {
            hit = 2;
            break;
        }
        r = gTruckFrontSphereZ[other->truck];
        gCollPoints[2].x = dx + r * m[0][2];
        gCollPoints[2].y = dy + r * m[1][2];
        gCollPoints[2].z = dz + r * m[2][2];
        ex = gCollPoints[2].x - gCollPoints[0].x;
        ey = gCollPoints[2].y - gCollPoints[0].y;
        dv = gCollPoints[2].z - gCollPoints[0].z;
        dist = fs + fo;
        dist *= dist;
        r = ex * ex + ey * ey + dv * dv;
        if (r < dist) {
            hit = 1;
            break;
        }
        r = gTruckRearSphereZ[self->truck];
        gCollPoints[1].x = r * gCollRacerMtx[0][2];
        gCollPoints[1].y = r * gCollRacerMtx[1][2];
        gCollPoints[1].z = r * gCollRacerMtx[2][2];
        ex = gCollPoints[2].x - gCollPoints[1].x;
        ey = gCollPoints[2].y - gCollPoints[1].y;
        dv = gCollPoints[2].z - gCollPoints[1].z;
        dist = rs + fo;
        dist *= dist;
        r = ex * ex + ey * ey + dv * dv;
        if (r < dist) {
            hit = 3;
            break;
        }
        ex = gCollPoints[3].x - gCollPoints[1].x;
        ey = gCollPoints[3].y - gCollPoints[1].y;
        dv = gCollPoints[3].z - gCollPoints[1].z;
        dist = rs + ro;
        dist *= dist;
        r = ex * ex + ey * ey + dv * dv;
        if (r < dist) {
            hit = 4;
            break;
        }
        gCollTmp4 = mid = (fs + rs) * 0.5f;
        gCollPoints[0].x = (gCollPoints[1].x + gCollPoints[0].x) * 0.5f;
        gCollPoints[0].y = (gCollPoints[1].y + gCollPoints[0].y) * 0.5f;
        gCollPoints[0].z = (gCollPoints[1].z + gCollPoints[0].z) * 0.5f;
        ex = gCollPoints[3].x - gCollPoints[0].x;
        ey = gCollPoints[3].y - gCollPoints[0].y;
        dv = gCollPoints[3].z - gCollPoints[0].z;
        dist = mid + fo;
        dist *= dist;
        r = ex * ex + ey * ey + dv * dv;
        if (r < dist) {
            hit = 3;
            break;
        }
        ex = gCollPoints[2].x - gCollPoints[0].x;
        ey = gCollPoints[2].y - gCollPoints[0].y;
        dv = gCollPoints[2].z - gCollPoints[0].z;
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
        r = -gCollRacerDelta.y;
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
            if (other->helmetValue == 0) {
                if (!(f & 0x04000000)) {
                    gCollVelDelta.x = other->vel.x * 0.85f - other->vel.x;
                    gCollVelDelta.z = other->vel.z * 0.85f - other->vel.z;
                    if (other->vel.y > 0.0f) {
                        gCollVelDelta.y = other->vel.y * 0.85f - other->vel.y;
                    } else {
                        gCollVelDelta.y = 0.0f;
                    }
                    v = &gCollVelDelta;
                    Bump(other, v);
                }
                other->vel.y -= self->speed * 0.05f + self->params->mass * FloatRecipSafe(other->params->mass) * gGravity;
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
                skid = self->wheelObj = ObjCloneAttached(other->body);
                if (skid != NULL) {
                    if (self->flags & 0x100000) {
                        skid->kind = 2;
                    }
                    RacerAttachWheelObj(self, self->wheelObj->kind);
                    if (other->flags & 2) {
                        SoundPlayAtPlayerBody(gRacerHitSounds[RacerHitInline(other, self)], other->body, 0xFF);
                    } else if (self->flags & 2) {
                        SoundPlayAtPlayerBody(gRacerHitSounds[RacerHitInline(other, self)], self->body, 0xFF);
                    }
                }
            }
            return 0x80;
        }
        if (r <= -128.0f) {
            if (self->helmetValue == 0) {
                if (!(g & 0x04000000)) {
                    gCollVelDelta.x = self->vel.x * 0.85f - self->vel.x;
                    gCollVelDelta.z = self->vel.z * 0.85f - self->vel.z;
                    if (self->vel.y > 0.0f) {
                        gCollVelDelta.y = self->vel.y * 0.85f - self->vel.y;
                    } else {
                        gCollVelDelta.y = 0.0f;
                    }
                    v = &gCollVelDelta;
                    Bump(self, v);
                }
                self->vel.y -= other->speed * 0.05f + other->params->mass * FloatRecipSafe(self->params->mass) * gGravity;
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
                skid = other->wheelObj = ObjCloneAttached(self->body);
                if (skid != NULL) {
                    if (other->flags & 0x100000) {
                        skid->kind = 2;
                    }
                    RacerAttachWheelObj(other, other->wheelObj->kind);
                    if (other->flags & 2) {
                        SoundPlayAtPlayerBody(gRacerHitSounds[RacerHitInline(self, other)], other->body, 0xFF);
                    } else if (self->flags & 2) {
                        SoundPlayAtPlayerBody(gRacerHitSounds[RacerHitInline(self, other)], self->body, 0xFF);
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
        gCollRelVel.y = sm = other->vel.y - self->vel.y;
        a = sqrtf(gCollRelVel.x * gCollRelVel.x + sm * sm + gCollRelVel.z * gCollRelVel.z);
        gCollTmp0 = a * 0.0036525426f;
        if (gCollTmp0 > 1.0f) {
            gCollTmp0 = 1.0f;
        }
        n = gCollTmp0 * 9.0f;
        if (other->flags & 2) {
            SoundPlayAtRacer(gRacerImpactSounds[n], other, 0xFF);
        } else {
            SoundPlayAtRacer(gRacerImpactSounds[n], self, 0xFF);
        }
        RumbleRacerCollide(self, gCollTmp0);
        RumbleRacerCollide(other, gCollTmp0);
        if ((self->flags | other->flags) & 2) {
            gCollPoints[0].x = self->vel.x;
            gCollPoints[0].y = self->vel.y;
            gCollPoints[0].z = self->vel.z;
            if (self->progress <= other->progress) {
                obj = other->body;
                gCollPoints[0].x += gCollRelVel.x * 0.2f;
                gCollPoints[0].y += gCollRelVel.y * 0.2f;
                gCollPoints[0].z += gCollRelVel.z * 0.2f;
            } else {
                obj = gCollObj;
                gCollPoints[0].x += gCollRelVel.x * 0.8f;
                gCollPoints[0].y += gCollRelVel.y * 0.8f;
                gCollPoints[0].z += gCollRelVel.z * 0.8f;
            }
            obj = ParticleSpawnAt(obj, &gCollPoints[0]);
            if (obj != NULL) {
                obj->x = pos->x + gCollRacerDelta.x * 0.5f;
                obj->y = pos->y + gCollRacerDelta.y * 0.5f;
                obj->z = pos->z + gCollRacerDelta.z * 0.5f;
                if ((obj->owner != (s32)gCameraTargets[0] && (gCameraTargets[0]->flags & gObjFlagCameraSettled)) || gNumPlayers == 2) {
                    obj->x += gCollRacerMtx[0][2] * 256.0f;
                    obj->y += gCollRacerMtx[1][2] * 256.0f;
                    obj->z += gCollRacerMtx[2][2] * 256.0f;
                }
            }
        }
        gCollRacerDelta.x = other->pos.x - self->pos.x;
        gCollRacerDelta.y = other->pos.y - self->pos.y;
        gCollRacerDelta.z = other->pos.z - self->pos.z;
        inv = gCollRacerDelta.x * gCollRacerDelta.x + gCollRacerDelta.y * gCollRacerDelta.y + gCollRacerDelta.z * gCollRacerDelta.z;
        inv = FloatRecipSafe(sqrtf(inv));
        gCollRacerDelta.x *= inv;
        gCollRacerDelta.y *= inv;
        gCollRacerDelta.z *= inv;
        a = FloatRecipSafe(a);
        gCollRelVel.x *= a;
        gCollRelVel.y *= a;
        gCollRelVel.z *= a;
        gCollTmp4 = self->speed + other->speed;
        if (!(other->flags & 0x20)) {
            gCollPoints[0].x = AngleSinCos(self->heading, &gCollPoints[0].z);
            gCollPoints[2].x = AngleSinCos(MathAngleFromFloat(&other->angle[1]), &gCollPoints[2].z);
            r = gCollPoints[0].x * gCollPoints[2].x + gCollPoints[0].z * gCollPoints[2].z;
            if (r < 0.0f) {
                a = (r + 1.0f) * 0.3926991f;
            } else {
                a = (1.0f - r) * 0.3926991f;
            }
            if (gCollPoints[2].z * gCollPoints[0].x - gCollPoints[2].x * gCollPoints[0].z < 0.0f) {
                a = -a;
            }
            a *= self->params->grip * self->speed * FloatRecipSafe(other->params->grip * gCollTmp4);
            if (other->helmetValue != 0) {
                a *= 0.5f;
            }
            if (self->helmetValue != 0) {
                a *= 1.5f;
            }
            switch (hit) {
            case 1:
                other->angVel.y += a;
                break;
            case 3:
                other->angVel.y += a;
                break;
            case 2:
            case 4:
                other->angVel.y -= a;
                break;
            }
            if (other->angVel.y > 0.18f) {
                other->angVel.y = 0.18f;
            } else if (other->angVel.y < -0.18f) {
                other->angVel.y = -0.18f;
            }
            other->angle[1] += gPhysicsStep * other->angVel.y * 6.8356525e8f;
        }
        if (!(self->flags & 0x20)) {
            gCollPoints[0].x = AngleSinCos(other->heading, &gCollPoints[0].z);
            gCollPoints[2].x = AngleSinCos(MathAngleFromFloat(&self->angle[1]), &gCollPoints[2].z);
            r = gCollPoints[0].x * gCollPoints[2].x + gCollPoints[0].z * gCollPoints[2].z;
            if (r < 0.0f) {
                a = (r + 1.0f) * 0.3926991f;
            } else {
                a = (1.0f - r) * 0.3926991f;
            }
            if (gCollPoints[2].z * gCollPoints[0].x - gCollPoints[2].x * gCollPoints[0].z < 0.0f) {
                a = -a;
            }
            a *= other->params->grip * other->speed * FloatRecipSafe(self->params->grip * gCollTmp4);
            if (self->helmetValue != 0) {
                a *= 0.5f;
            }
            if (other->helmetValue != 0) {
                a *= 1.5f;
            }
            switch (hit) {
            case 1:
                self->angVel.y += a;
                break;
            case 3:
                self->angVel.y += a;
                break;
            case 2:
            case 4:
                self->angVel.y -= a;
                break;
            }
            if (self->angVel.y > 0.18f) {
                self->angVel.y = 0.18f;
            } else if (self->angVel.y < -0.18f) {
                self->angVel.y = -0.18f;
            }
            self->angle[1] += gPhysicsStep * self->angVel.y * 6.8356525e8f;
        }
        gCollPoints[1].x = self->vel.x;
        gCollPoints[1].y = self->vel.y;
        gCollPoints[1].z = self->vel.z;
        mi = FloatRecipSafe(self->params->mass + other->params->mass);
        md = self->params->mass - other->params->mass;
        gCollRacerAxisWeight.y = 0.2f;
        gCollRacerAxisWeight.x = gCollRacerDelta.x * 0.6f * gCollRelVel.x;
        gCollRacerAxisWeight.z = gCollRacerDelta.z * 0.6f * gCollRelVel.z;
        gCollPoints[0].x = (gCollYawCos * gCollRacerAxisWeight.x - gCollYawSin * gCollRacerAxisWeight.z) * 1.75f;
        gCollPoints[0].z = gCollYawSin * gCollRacerAxisWeight.x + gCollYawCos * gCollRacerAxisWeight.z;
        gCollRacerAxisWeight.x = a = gCollYawCos * gCollPoints[0].x + gCollYawSin * gCollPoints[0].z;
        gCollRacerAxisWeight.z = gCollYawCos * gCollPoints[0].z - gCollYawSin * gCollPoints[0].x;
        gCollRacerAxisWeight.x = cl = a < 0.0f ? -a + 0.1f : a + 0.1f;
        if (cl > 1.0f) {
            gCollRacerAxisWeight.x = 1.0f;
        }
        ey = gCollRacerAxisWeight.z;
        gCollRacerAxisWeight.z = cl = ey < 0.0f ? -ey + 0.1f : ey + 0.1f;
        if (cl > 1.0f) {
            gCollRacerAxisWeight.z = 1.0f;
        }
        gCollVelDelta.x = (self->vel.x * md + 2.0f * other->params->mass * other->vel.x) * mi * gCollRacerAxisWeight.x;
        gCollVelDelta.y = (self->vel.y * md + 2.0f * other->params->mass * other->vel.y) * mi * gCollRacerAxisWeight.y;
        gCollVelDelta.z = (self->vel.z * md + 2.0f * other->params->mass * other->vel.z) * mi * gCollRacerAxisWeight.z;
        gCollVelDelta.x += self->vel.x * (1.0f - gCollRacerAxisWeight.x);
        gCollVelDelta.y += self->vel.y * (1.0f - gCollRacerAxisWeight.y);
        gCollVelDelta.z += self->vel.z * (1.0f - gCollRacerAxisWeight.z);
        gCollVelDelta.x -= gCollRacerDelta.x * 7.822222f;
        gCollVelDelta.z -= gCollRacerDelta.z * 7.822222f;
        gCollVelDelta.x -= self->vel.x;
        gCollVelDelta.y -= self->vel.y;
        gCollVelDelta.z -= self->vel.z;
        self->vel.x += gCollVelDelta.x;
        self->vel.y += gCollVelDelta.y;
        self->vel.z += gCollVelDelta.z;
        self->accel.x = gCollVelDelta.x;
        self->accel.y = gCollVelDelta.y;
        self->accel.z = gCollVelDelta.z;
        md = -md;
        c = AngleSinCos(MathAngleFromFloat(&other->angle[1]), &s);
        gCollRacerAxisWeight.x = gCollRacerDelta.x * 0.6f * gCollRelVel.x;
        gCollRacerAxisWeight.z = gCollRacerDelta.z * 0.6f * gCollRelVel.z;
        gCollPoints[0].x = (s * gCollRacerAxisWeight.x - c * gCollRacerAxisWeight.z) * 1.75f;
        gCollPoints[0].z = c * gCollRacerAxisWeight.x + s * gCollRacerAxisWeight.z;
        gCollRacerAxisWeight.x = s * gCollPoints[0].x + c * gCollPoints[0].z;
        gCollRacerAxisWeight.z = s * gCollPoints[0].z - c * gCollPoints[0].x;
        gCollRacerAxisWeight.x = cl = gCollRacerAxisWeight.x < 0.0f ? -gCollRacerAxisWeight.x + 0.1f : gCollRacerAxisWeight.x + 0.1f;
        if (cl > 1.0f) {
            gCollRacerAxisWeight.x = 1.0f;
        }
        ey = gCollRacerAxisWeight.z;
        gCollRacerAxisWeight.z = cl = ey < 0.0f ? -ey + 0.1f : ey + 0.1f;
        if (cl > 1.0f) {
            gCollRacerAxisWeight.z = 1.0f;
        }
        gCollVelDelta.x = (other->vel.x * md + 2.0f * self->params->mass * gCollPoints[1].x) * mi * gCollRacerAxisWeight.x;
        gCollVelDelta.y = (other->vel.y * md + 2.0f * self->params->mass * gCollPoints[1].y) * mi * gCollRacerAxisWeight.y;
        gCollVelDelta.z = (other->vel.z * md + 2.0f * self->params->mass * gCollPoints[1].z) * mi * gCollRacerAxisWeight.z;
        gCollVelDelta.x += other->vel.x * (1.0f - gCollRacerAxisWeight.x);
        gCollVelDelta.y += other->vel.y * (1.0f - gCollRacerAxisWeight.y);
        gCollVelDelta.z += other->vel.z * (1.0f - gCollRacerAxisWeight.z);
        gCollVelDelta.x += gCollRacerDelta.x * 7.822222f;
        gCollVelDelta.z += gCollRacerDelta.z * 7.822222f;
        gCollVelDelta.x -= other->vel.x;
        gCollVelDelta.y -= other->vel.y;
        gCollVelDelta.z -= other->vel.z;
        other->vel.x += gCollVelDelta.x;
        other->vel.y += gCollVelDelta.y;
        other->vel.z += gCollVelDelta.z;
        other->accel.x = gCollVelDelta.x;
        other->accel.y = gCollVelDelta.y;
        other->accel.z = gCollVelDelta.z;
        self->pos.x = self->pos.x * 0.6f + pos->x * 0.4f;
        self->pos.y = self->pos.y * 0.6f + pos->y * 0.4f;
        self->pos.z = self->pos.z * 0.6f + pos->z * 0.4f;
        return 1;
    }
    return 0;
}
