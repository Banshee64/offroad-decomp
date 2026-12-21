/* Racer collisions with racers, track edges, props, objects and pickups;
 * position step (0x80007AB0-0x80010FB0).
 * One retail object: a pad word follows it. */
/* module: 0x80007AB0 0x80010FB0 */
/* kmc-flags: -g */
#include "offroad_object.h"
#include "offroad_scene.h"
#include "offroad_race.h"
#include "offroad_camera.h"
#include "offroad_draw.h"
#include "offroad_racer.h"
#include "offroad_track.h"
#include "offroad_sound.h"
#include "offroad_collision.h"
#include "offroad_rewards.h"
#include "offroad_scheduler_matching.h"

typedef struct {
    s32 x, y, z;
} Rot;

extern void RacerAutoSteer(Racer *);
extern float gCollRadius;
extern const float gTruckFrontSphereZ[];
extern const float gTruckRearSphereZ[];
extern const float gTruckFrontRadius[];
extern const float gTruckRearRadius[];
extern RacerVec3 gCollRacerDelta;
extern RacerVec3 gCollRacerAxisWeight;
extern RacerVec3 gCollVelDelta; /* push-back velocity */
extern RacerVec3 gCollRelVel;
extern float gCollTmp0;
extern float gCollTmp4, gCollTmp5, gCollTmp6, gCollTmp7;
extern RacerVec3 gCollPoints[4]; /* [0] probe point, [1] ground normal out */
extern float gGravity;
extern s32 gRacerHitSounds[];
extern s32 gRacerImpactSounds[];
extern float gPhysicsStep;
extern float gCollYawCos;
extern float gCollYawSin;
extern float sqrtf(float);
extern float FloatRecipSafe(float);
extern s32 RacerHitInline(Racer *, Racer *);
extern void RumbleRacerCollide(Racer *, float);
extern float gCollTmp8;
extern s32 AngleAtan2(float, float);
extern RacerVec3 gCollProposedPos;
extern SceneModel *gCollBounds;
extern TrackXZ gEdgeOffset;
extern TrackXZ gEdgeDir;
extern TrackXZ gEdgeNormal;
extern float gCollTmp1;
extern float gCollTmp14;
extern s32 gCollSection;
extern s32 gHitEffectTemplate;
extern s32 gEdgeScrapeSounds[];
extern s32 TrackEdgeTest(Racer *, TrackXZ **, TrackXZ *, TrackXZ *, TrackXZ *);
extern void RacerStartRecovery(Racer *, s32);
extern s32 *gCollSectionProps;
extern float gCollRadiusSq;
extern float gCollTmp9;
extern float gCollTmp10, gCollTmp11, gCollTmp12, gCollTmp13;
extern float gCollTmp15;
extern float gCollTmp16, gCollTmp17, gCollTmp18, gCollTmp19;
extern u32 gLow16Mask;
extern s32 gPropHitSounds[];
extern void PropFallAngledTask(void);
extern void PropFallTask(void);
extern u32 gObjFlagRound;
extern u32 gObjFlagBreakable;
extern RacerVec3 gCollPosFix;
extern RacerVec3 gCollSpinImpulse;
extern float gCollTmp2, gCollTmp3;
extern RacerVec3 *gPathEdgeB;
extern RacerVec3 *gPathEdgeA;
extern s32 gProp9HitTemplate;
extern RacerVec3 *gSubXformVertsPtr;
extern float *gCollPropMtxPtr;
extern float RandSignedA(void);
extern void RacerStartSpinOut(Racer *, s32);
extern float func_8005D190(float);
extern const s8 gTumbleObjAttachByKind[];
extern const s32 gTumbleObjHitSounds[];
extern const s32 gTumbleObjLandSounds[];
extern const s32 gBounceObjLandSounds[];
extern const s32 gBounceObjHitSounds[];
extern const s32 gBreakObjHitSounds[];
extern const s32 gBreakDebrisLandSounds[];
extern const float gBreakObjDragByKind[];
extern const float gBounceObjDragByKind[];
extern s32 *gObjBreakDebris[];
extern s32 gObjSheetImageBases[];
extern RacerVec3 *gThrowVelPtr;
extern s32 gPathObjKnocked;
extern float RandSigned(void);
extern float ObjKnockSpinRate(float *, float, float, float, float);
extern void RacerStartFlip(Racer *, s32, s32);
extern void ObjTumbleTask(void);
extern void ObjBounce75Task(void);
extern void ObjBounce50Task(void);
extern SceneObject *gPickupListHead; /* pickup objects */
extern void RacerStepPosition(Racer *, RacerVec3 *);
extern int RacerCollideEdge(Racer *, RacerVec3 *);
extern int RacerCollideCeiling(Racer *, RacerVec3 *);
extern int RacerCollideRacers(Racer *, RacerVec3 *);
extern int RacerCollideProps(Racer *, RacerVec3 *);
extern int RacerCollideLooseProps(Racer *, RacerVec3 *);
extern int RacerCollideObjects(Racer *, RacerVec3 *);
extern void RacerCollectPickups(Racer *);

/* Empty hit hook: RacerCollideProps calls it with (object, racer) for a prop
   that is not breakable, RacerCollideObjects for an object it does not knock away. */
void RacerHitObjStub(SceneObject *object, Racer *racer) {
}

/* Switch a racer to CPU steering (RacerAutoSteer) unless flag 8 is set:
 * clear the 0x40000000 flag (also in gPadEnableMask for flag-2 racers) and
 * set controlTimer from base and forwardSpeed. */
void RacerStartRecovery(Racer *racer, s32 base)
{
    if (!(racer->flags & 8)) {
        u32 flags;
        float speed;

        racer->controlFunc = RacerAutoSteer;
        flags = racer->flags;
        racer->flags = flags & ~0x40000000;
        if (flags & 2) {
            gPadEnableMask &= ~0x40000000;
        }
        speed = racer->forwardSpeed;
        racer->controlTimer = base + 10;
        if (speed > 0.0f) {
            racer->controlTimer = base + 25;
        } else if (speed < -19.555555f) {
            racer->controlTimer = base - 5;
        }
    }
}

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
 * - Bump takes its vector through `v` so .x is read via a register.
 * Casts: gCollObj is a SceneObject (props too); here it is self's body, and
 * SoundPlayAtPlayerBody takes the body as its SceneObject head. */

#ifndef NULL
#define NULL 0
#endif

static __inline__ void Bump(Racer *racer, RacerVec3 *delta)
{
    racer->accel.x = delta->x;
    racer->accel.y = delta->y;
    racer->accel.z = delta->z;
    racer->vel.x += delta->x;
    racer->vel.y += delta->y;
    racer->vel.z += delta->z;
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
    float (*otherMtx)[4];
    s32 i;
    u32 hit;
    s32 progressGap;
    s32 n;
    s32 j;
    u32 otherFlags;
    u32 selfFlags;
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
    float otherCos;
    float otherSin;
    SceneObject *skid;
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
        if (((progressGap = other->progress - self->progress) < 0 ? -progressGap : progressGap) > 0x600) {
            continue;
        }
        gCollRacerDelta.x = dx = other->pos.x - pos->x;
        gCollRacerDelta.z = dz = other->pos.z - pos->z;
        inv = dx * dx + dz * dz;
        if (inv > 331776.0f) {
            continue;
        }
        gCollRacerDelta.y = dy = other->pos.y - pos->y;
        r = gCollRadius + other->body->model->radius;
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
        otherMtx = gRacerMatrices[other->index].m;
        gCollTmp4 = fs = gTruckFrontRadius[self->truck];
        gCollTmp5 = rs = gTruckRearRadius[self->truck];
        r = gTruckFrontSphereZ[self->truck];
        gCollTmp6 = fo = gTruckFrontRadius[other->truck];
        gCollTmp7 = ro = gTruckRearRadius[other->truck];
        gCollPoints[0].x = r * gCollRacerMtx->m[0][2];
        gCollPoints[0].y = r * gCollRacerMtx->m[1][2];
        gCollPoints[0].z = r * gCollRacerMtx->m[2][2];
        r = gTruckRearSphereZ[other->truck];
        gCollPoints[3].x = dx + r * otherMtx[0][2];
        gCollPoints[3].y = dy + r * otherMtx[1][2];
        gCollPoints[3].z = dz + r * otherMtx[2][2];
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
        gCollPoints[2].x = dx + r * otherMtx[0][2];
        gCollPoints[2].y = dy + r * otherMtx[1][2];
        gCollPoints[2].z = dz + r * otherMtx[2][2];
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
        gCollPoints[1].x = r * gCollRacerMtx->m[0][2];
        gCollPoints[1].y = r * gCollRacerMtx->m[1][2];
        gCollPoints[1].z = r * gCollRacerMtx->m[2][2];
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
        otherFlags = other->flags;
        if (otherFlags & 0x100000) {
            r -= 144.0f;
        }
        selfFlags = self->flags;
        if (selfFlags & 0x100000) {
            r += 144.0f;
        }
        if (otherFlags & 0x200000) {
            r += 112.0f;
        }
        if (selfFlags & 0x200000) {
            r -= 112.0f;
        }
        if (r >= 128.0f) {
            if (other->helmetValue == 0) {
                if (!(otherFlags & 0x04000000)) {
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
                other->vel.y -= self->speed * 0.05f + self->params->bodyMass * FloatRecipSafe(other->params->bodyMass) * gGravity;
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
                skid = self->wheelObj = ObjCloneAttached((SceneObject *)other->body); /* truck bodies are scene objects */
                if (skid != NULL) {
                    if (self->flags & 0x100000) {
                        skid->kind = 2;
                    }
                    RacerAttachWheelObj(self, self->wheelObj->kind);
                    if (other->flags & 2) {
                        SoundPlayAtPlayerBody(gRacerHitSounds[RacerHitInline(other, self)], (SceneObject *)other->body, 0xFF);
                    } else if (self->flags & 2) {
                        SoundPlayAtPlayerBody(gRacerHitSounds[RacerHitInline(other, self)], (SceneObject *)self->body, 0xFF);
                    }
                }
            }
            return 0x80;
        }
        if (r <= -128.0f) {
            if (self->helmetValue == 0) {
                if (!(selfFlags & 0x04000000)) {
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
                self->vel.y -= other->speed * 0.05f + other->params->bodyMass * FloatRecipSafe(self->params->bodyMass) * gGravity;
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
                skid = other->wheelObj = ObjCloneAttached((SceneObject *)self->body); /* truck bodies are scene objects */
                if (skid != NULL) {
                    if (other->flags & 0x100000) {
                        skid->kind = 2;
                    }
                    RacerAttachWheelObj(other, other->wheelObj->kind);
                    if (other->flags & 2) {
                        SoundPlayAtPlayerBody(gRacerHitSounds[RacerHitInline(self, other)], (SceneObject *)other->body, 0xFF);
                    } else if (self->flags & 2) {
                        SoundPlayAtPlayerBody(gRacerHitSounds[RacerHitInline(self, other)], (SceneObject *)self->body, 0xFF);
                    }
                }
            }
            return 0x100;
        }
        if (selfFlags & 0x06000000) {
            j = 0x100;
            if (selfFlags & 0x02000000) {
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
                obj = (RacerBody *)gCollObj;
                gCollPoints[0].x += gCollRelVel.x * 0.8f;
                gCollPoints[0].y += gCollRelVel.y * 0.8f;
                gCollPoints[0].z += gCollRelVel.z * 0.8f;
            }
            obj = (RacerBody *)ParticleSpawnAt(obj, &gCollPoints[0]); /* only the shared object header is used */
            if (obj != NULL) {
                obj->pos.x = pos->x + gCollRacerDelta.x * 0.5f;
                obj->pos.y = pos->y + gCollRacerDelta.y * 0.5f;
                obj->pos.z = pos->z + gCollRacerDelta.z * 0.5f;
                if ((obj->slot != (s32)gCameraTargets[0] && (gCameraTargets[0]->flags & gObjFlagCameraSettled)) || gNumPlayers == 2) {
                    obj->pos.x += gCollRacerMtx->m[0][2] * 256.0f;
                    obj->pos.y += gCollRacerMtx->m[1][2] * 256.0f;
                    obj->pos.z += gCollRacerMtx->m[2][2] * 256.0f;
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
            a *= self->params->bumpWeight * self->speed * FloatRecipSafe(other->params->bumpWeight * gCollTmp4);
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
            a *= other->params->bumpWeight * other->speed * FloatRecipSafe(self->params->bumpWeight * gCollTmp4);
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
        mi = FloatRecipSafe(self->params->bodyMass + other->params->bodyMass);
        md = self->params->bodyMass - other->params->bodyMass;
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
        gCollVelDelta.x = (self->vel.x * md + 2.0f * other->params->bodyMass * other->vel.x) * mi * gCollRacerAxisWeight.x;
        gCollVelDelta.y = (self->vel.y * md + 2.0f * other->params->bodyMass * other->vel.y) * mi * gCollRacerAxisWeight.y;
        gCollVelDelta.z = (self->vel.z * md + 2.0f * other->params->bodyMass * other->vel.z) * mi * gCollRacerAxisWeight.z;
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
        otherSin = AngleSinCos(MathAngleFromFloat(&other->angle[1]), &otherCos);
        gCollRacerAxisWeight.x = gCollRacerDelta.x * 0.6f * gCollRelVel.x;
        gCollRacerAxisWeight.z = gCollRacerDelta.z * 0.6f * gCollRelVel.z;
        gCollPoints[0].x = (otherCos * gCollRacerAxisWeight.x - otherSin * gCollRacerAxisWeight.z) * 1.75f;
        gCollPoints[0].z = otherSin * gCollRacerAxisWeight.x + otherCos * gCollRacerAxisWeight.z;
        gCollRacerAxisWeight.x = otherCos * gCollPoints[0].x + otherSin * gCollPoints[0].z;
        gCollRacerAxisWeight.z = otherCos * gCollPoints[0].z - otherSin * gCollPoints[0].x;
        gCollRacerAxisWeight.x = cl = gCollRacerAxisWeight.x < 0.0f ? -gCollRacerAxisWeight.x + 0.1f : gCollRacerAxisWeight.x + 0.1f;
        if (cl > 1.0f) {
            gCollRacerAxisWeight.x = 1.0f;
        }
        ey = gCollRacerAxisWeight.z;
        gCollRacerAxisWeight.z = cl = ey < 0.0f ? -ey + 0.1f : ey + 0.1f;
        if (cl > 1.0f) {
            gCollRacerAxisWeight.z = 1.0f;
        }
        gCollVelDelta.x = (other->vel.x * md + 2.0f * self->params->bodyMass * gCollPoints[1].x) * mi * gCollRacerAxisWeight.x;
        gCollVelDelta.y = (other->vel.y * md + 2.0f * self->params->bodyMass * gCollPoints[1].y) * mi * gCollRacerAxisWeight.y;
        gCollVelDelta.z = (other->vel.z * md + 2.0f * self->params->bodyMass * gCollPoints[1].z) * mi * gCollRacerAxisWeight.z;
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

/* Compare the direction from other to racer with other's heading and return 1
   when they are within ~22.5 degrees (|cos| > 0.9239, ahead or behind), else 0.
   Returns 0 when racer's helmetValue is set, or when other faces away from racer
   and their speeds are less than 39.1 apart. */
s32 RacerHitInline(Racer *racer, Racer *other)
{
    s32 n = 0;

    if (racer->helmetValue != 0) {
        return 0;
    }
    gCollTmp8 = racer->speed - other->speed;
    gCollTmp4 = AngleSinCos(AngleAtan2(racer->pos.x - other->pos.x, racer->pos.z - other->pos.z), &gCollTmp5);
    gCollTmp6 = AngleSinCos(other->heading, &gCollTmp7);
    gCollTmp4 = gCollTmp4 * gCollTmp6 + gCollTmp5 * gCollTmp7;
    if (gCollTmp4 < 0.0f) {
        if ((gCollTmp8 = (gCollTmp8 < 0.0f) ? -gCollTmp8 : gCollTmp8) < 39.1111107f) {
            return 0;
        }
    }
    if ((gCollTmp4 < 0.0f) ? (0.9239f < -gCollTmp4) : (0.9239f < gCollTmp4)) {
        n++;
    }
    return n;
}

/* Pick the outer edge on the racer's side (outerLeft when roadPos < 0.5),
   store the unit direction of segment from->to in `dir`, its normal in
   `normal` (sign depending on the side) and the offset from node `from`
   to gCollProposedPos (x, z) in `offset`. Returns 0 when that point lies
   more than gCollRadius along the normal (distance kept in gCollTmp0),
   else 2. */
s32 TrackEdgeTest(Racer *racer, TrackXZ **pathOut, TrackXZ *offset, TrackXZ *dir, TrackXZ *normal)
{
    TrackXZ *path;
    float inv;

    if (racer->roadPos < 0.5f) {
        path = racer->path->outerLeft;
    } else {
        path = racer->path->outerRight;
    }
    *pathOut = path;
    dir->x = path[racer->pathPoint].x - path[racer->prevPathPoint].x;
    dir->z = path[racer->pathPoint].z - path[racer->prevPathPoint].z;
    inv = FloatRecipSafe(sqrtf(dir->x * dir->x + dir->z * dir->z));
    dir->x *= inv;
    dir->z *= inv;
    if (path == racer->path->outerLeft) {
        normal->x = dir->z;
        normal->z = -dir->x;
    } else {
        normal->x = -dir->z;
        normal->z = dir->x;
    }
    offset->x = gCollProposedPos.x - path[racer->prevPathPoint].x;
    offset->z = gCollProposedPos.z - path[racer->prevPathPoint].z;
    gCollTmp0 = normal->x * offset->x + normal->z * offset->z;
    if (gCollRadius < gCollTmp0) {
        return 0;
    }
    return 2;
}

/* Keep the racer off the track edge: project the four bounds corners
   (rotated by the car-type matrix) onto the edge normal of the racer's
   path segment; when a corner crosses the edge, push the car back, bleed
   speed along the edge, turn the car away and record the scrape. Returns
   0 when the car is clear of the edge, else 2. */
s32 RacerCollideEdge(Racer *racer, RacerVec3 *pos)
{
    TrackXZ *path;
    float (*mtx)[4];
    SceneObject *spark;
    SceneTask *debris; /* the hit effect's motion task */
    s32 fromPoint;
    s32 ang;
    s32 i;
    s32 n;
    s32 best;
    s32 turn;
    float min;
    float second;
    float push;
    float sign;

    racer->edgeCorner = -1;
    racer->flags &= ~0x40000;
    fromPoint = racer->prevPathPoint;
    if (TrackEdgeTest(racer, &path, &gEdgeOffset, &gEdgeDir, &gEdgeNormal) == 0) {
    clear:
        racer->edgeClearTime++;
        return 0;
    }
    gCollTmp1 = -(gEdgeNormal.x * racer->vel.x + gEdgeNormal.z * racer->vel.z);
    if (gCollTmp1 < 0.0f) {
        goto clear; /* shared tail: separate copies do not match */
    }
    ang = AngleAtan2Lerp(gEdgeDir.x, gEdgeDir.z);
    gCollTmp0 = gEdgeDir.x * gCollYawSin + gEdgeDir.z * gCollYawCos;
    if (gCollTmp0 < 0.0f) {
        ang -= 0x80000000;
    }
    mtx = gRacerMtxPtrs[racer->index]->m;
    gCollPoints[0].x = gCollBounds->max.x;
    gCollPoints[0].z = gCollBounds->max.z;
    gCollPoints[1].x = gCollBounds->min.x;
    gCollPoints[1].z = gCollBounds->max.z;
    gCollPoints[2].x = gCollBounds->max.x;
    gCollPoints[2].z = gCollBounds->min.z;
    gCollPoints[3].x = gCollBounds->min.x;
    gCollPoints[3].z = gCollBounds->min.z;
    n = 0;
    min = 0.0f;
    second = min;
    for (i = 0; i < 4; i++) {
        gEdgeOffset.x = gCollPoints[i].x * mtx[0][0] + gCollPoints[i].z * mtx[0][2] + pos->x - path[fromPoint].x;
        gEdgeOffset.z = gCollPoints[i].x * mtx[2][0] + gCollPoints[i].z * mtx[2][2] + pos->z - path[fromPoint].z;
        gCollTmp0 = gEdgeNormal.x * gEdgeOffset.x + gEdgeNormal.z * gEdgeOffset.z;
        gCollPoints[i].y = gCollTmp0;
        if (gCollTmp0 < 0.0f) {
            n++;
            if (gCollTmp0 < min) {
                second = min;
                min = gCollTmp0;
                best = i;
            } else if (gCollTmp0 < second) {
                second = gCollTmp0;
            }
        }
    }
    if (n == 0) {
        goto clear; /* shared tail: separate copies do not match */
    }
    if (racer->wheel[best].terrainFlags != 0 || (gTrackSections[racer->section].flags & 2)) {
        if (gCollTmp1 > 46.933334f) {
            gCollTmp1 = 46.933334f;
        }
        racer->vel.x += gCollTmp1 * gEdgeNormal.x;
        racer->vel.z += gCollTmp1 * gEdgeNormal.z;
    } else {
        push = gCollTmp1 * 0.1f;
        racer->vel.x += push * gEdgeNormal.x;
        racer->vel.z += push * gEdgeNormal.z;
        if ((racer->grip[0] += 0.2f) > 1.0f) {
            racer->grip[0] = 1.0f;
        }
    }
    if (best < 2 || (racer->wheel[best].terrainFlags == 0 && racer->forwardSpeed > 0.0f)) {
        if ((gCollTmp0 = racer->accel.x * AngleSinCosLerp(ang, &gCollTmp1)) > 0.0f) {
            racer->vel.x -= gCollTmp0;
        }
        if ((gCollTmp0 = racer->accel.z * gCollTmp1) > 0.0f) {
            racer->vel.z -= gCollTmp0;
        }
    } else if (racer->forwardSpeed < 0.0f) {
        racer->vel.x *= 0.7f;
        racer->vel.z *= 0.7f;
    } else {
        gCollTmp0 = racer->speed * 0.02f * AngleSinCosLerp(ang, &gCollTmp1);
        if (gCollTmp0 * racer->vel.x > 0.0f) {
            racer->vel.x -= gCollTmp0;
        }
        gCollTmp0 = racer->speed * 0.02f * gCollTmp1;
        if (gCollTmp0 * racer->vel.z > 0.0f) {
            racer->vel.z -= gCollTmp0;
        }
    }
    if (n >= 2) {
        gEdgeOffset.x = -second * gEdgeNormal.x;
        gEdgeOffset.z = -second * gEdgeNormal.z;
        racer->pos.x += gEdgeOffset.x;
        racer->pos.z += gEdgeOffset.z;
        racer->accel.x += gEdgeOffset.x;
        racer->accel.z += gEdgeOffset.z;
        min -= second;
    }
    if (best >= 0) {
        if (best < 2) {
            gEdgeOffset.x = gCollPoints[best + 2].x * mtx[0][0] + gCollPoints[best + 2].z * mtx[0][2];
            gEdgeOffset.z = gCollPoints[best + 2].x * mtx[2][0] + gCollPoints[best + 2].z * mtx[2][2];
            gEdgeOffset.x = gCollPoints[best].x * mtx[0][0] + gCollPoints[best].z * mtx[0][2] - min * gEdgeNormal.x - gEdgeOffset.x;
            gEdgeOffset.z = gCollPoints[best].x * mtx[2][0] + gCollPoints[best].z * mtx[2][2] - min * gEdgeNormal.z - gEdgeOffset.z;
        } else if (best < 4) {
            gEdgeOffset.x = gCollPoints[best - 2].x * mtx[0][0] + gCollPoints[best - 2].z * mtx[0][2];
            gEdgeOffset.z = gCollPoints[best - 2].x * mtx[2][0] + gCollPoints[best - 2].z * mtx[2][2];
            gEdgeOffset.x = gEdgeOffset.x - (gCollPoints[best].x * mtx[0][0] + gCollPoints[best].z * mtx[0][2] - min * gEdgeNormal.x);
            gEdgeOffset.z = gEdgeOffset.z - (gCollPoints[best].x * mtx[2][0] + gCollPoints[best].z * mtx[2][2] - min * gEdgeNormal.z);
        }
    }
    turn = AngleAtan2Lerp(gEdgeOffset.x, gEdgeOffset.z);
    turn -= MathAngleFromFloat(&racer->angle[1]);
    if (turn >= 0 ? turn > 0x20000000 : -turn > 0x20000000) {
        turn >>= 2;
    }
    if (best < 2) {
        sign = 1.0f;
        if (best == 0) {
            sign = -1.0f;
        }
        if ((sign < 0.0f) != (racer->angVel.y < 0.0f)) {
            racer->angVel.y = 0.0f;
            racer->angle[1] += turn * 0.33f;
            gCollObj->angle[1] = MathAngleFromFloat(&racer->angle[1]);
        }
        gCollTmp0 = -(gEdgeNormal.x * gCollYawSin + gEdgeNormal.z * gCollYawCos);
        if (gCollTmp0 > 0.7071f) {
            gCollTmp14 = racer->vel.x * racer->vel.x + racer->vel.z * racer->vel.z;
            if (gCollTmp14 < 550.68445f) {
                RacerStartRecovery(racer, 0x3C);
            }
        }
    }
    MtxEuler(&gCollObj->angle[0], gScratchMtx->m);
    gEdgeOffset.x = (gCollPoints[best].x * mtx[0][0] + gCollPoints[best].z * mtx[0][2]) - (gCollPoints[best].x * gScratchMtx->m[0][0] + gCollPoints[best].z * gScratchMtx->m[0][2]);
    gEdgeOffset.z = (gCollPoints[best].x * mtx[2][0] + gCollPoints[best].z * mtx[2][2]) - (gCollPoints[best].x * gScratchMtx->m[2][0] + gCollPoints[best].z * gScratchMtx->m[2][2]);
    if ((gCollTmp0 = min * -0.1f) > 8.0f) {
        gCollTmp0 = 8.0f;
    }
    min += gCollTmp0;
    gEdgeOffset.x -= min * gEdgeNormal.x;
    gEdgeOffset.z -= min * gEdgeNormal.z;
    racer->pos.x += gEdgeOffset.x;
    racer->pos.z += gEdgeOffset.z;
    racer->accel.x += gEdgeOffset.x;
    racer->accel.z += gEdgeOffset.z;
    if (racer->edgeClearTime < 10 && (turn >= 0 ? turn <= 0x038E38E4 : -turn <= 0x038E38E4)) {
        racer->flags |= 0x40000;
    }
    racer->edgeCorner = best;
    if ((racer->flags & 2) && racer->speed > 5.866667f) {
        if (racer->wheel[best].terrainFlags != 0) {
            gCollTmp0 = racer->vel.x * AngleSinCosLerp(ang, &gCollTmp1);
            gCollTmp1 = gCollTmp1 * racer->vel.z;
            gCollTmp0 = gCollTmp0 * gCollTmp0 + gCollTmp1 * gCollTmp1;
            if (gCollTmp0 > 3915.9783f) {
                spark = ObjSpawnDropAt(&gHitEffectTemplate, gCollSection, gCollObj);
                if (spark != 0) {
                    spark->tag = (gCollSection << 16) | 0x8000;
                    spark->pos.x = gCollPoints[best].x * mtx[0][0] + gCollPoints[best].z * mtx[0][2] + pos->x - min * gEdgeNormal.x;
                    spark->pos.y = gCollPoints[best].x * mtx[1][0] + gCollPoints[best].z * mtx[1][2] + pos->y;
                    spark->pos.z = gCollPoints[best].x * mtx[2][0] + gCollPoints[best].z * mtx[2][2] + pos->z - min * gEdgeNormal.z;
                    debris = spark->task;
                    if (debris != 0) {
                        debris->vel[0] = racer->vel.x * 0.9f;
                        debris->vel[1] = racer->vel.y * 0.9f;
                        debris->vel[2] = racer->vel.z * 0.9f;
                    }
                }
            }
            if (best < 2 && !(racer->flags & 0x40000)) {
                SoundPlayForPlayer(gEdgeScrapeSounds[racer->wheel[best].terrainFlags], RacerPlayerIndex(racer));
            }
        }
    }
    racer->edgeClearTime = 0;
    return 2;
}

/* The header reads the six section counts through one walking pointer and
 * computes prop from it before the total is read in place (`left = *cursor -
 * left`), which is how retail allocates and schedules them. gCollVelDelta/C4 are
 * one struct global (stores through racer alias them), the task selection calls
 * TaskCreateRaw in both arms, and the tag is written lap | 0x8000 | left << 24. */

/* Test the racer at `pos` against the track props: a prop whose collision
   bit is clear, within reach and not below the car, inside the car's
   footprint (the rotated bounds corners split into two triangles) is hit.
   A hit pushes the racer back, starts the prop's sound task (or marks the
   prop) and plays the prop's crash sound for the player. Returns 4 on a
   hit, else 0. */
s32 RacerCollideLooseProps(Racer *racer, RacerVec3 *pos)
{
    s32 *cursor;
    TrackItem *prop;
    SceneModel *model;
    SceneObject *pobj;
    PropFallCtx *task;
    s32 result;
    s32 ready;
    s32 n1;
    s32 n2;
    s32 n3;
    s32 count;
    s32 left;
    s32 id;
    s32 j;
    s32 sectionGap;
    u32 tag;
    float dx;
    float dz;
    float pushScale;

    result = 0;
    ready = 0;
    cursor = gCollSectionProps;
    left = *cursor++;
    n1 = *cursor++;
    n2 = *cursor++;
    n3 = *cursor++;
    count = *cursor++;
    cursor++;
    prop = (TrackItem *)(cursor + 1);
    left += n1;
    left += n2;
    left += n3;
    prop += left;
    left = *cursor - left;
    for (count--; count != -1; prop++, count--) {
        if (prop->flags & 0x04000000) {
            model = ((SceneModel **)prop->model)[2];
        } else {
            model = prop->model;
        }
        id = (s16)(prop->kind >> 16);
        left--;
        if (gPropKnockedBits[(u32)id >> 5] & (1 << (id & 0x1F))) {
            continue;
        }
        dz = prop->pos.z - pos->z;
        dx = prop->pos.x - pos->x;
        if (dz * dz + dx * dx >= gCollRadiusSq) {
            continue;
        }
        if (prop->pos.y + model->max.y < pos->y) {
            continue;
        }
        if (!ready) {
            gCollPoints[0].x = gCollBounds->min.x * 1.25f * gCollYawCos + gCollBounds->max.z * 1.1f * gCollYawSin;
            gCollPoints[0].z = gCollBounds->min.x * 1.25f * -gCollYawSin + gCollBounds->max.z * 1.1f * gCollYawCos;
            gCollPoints[1].x = gCollBounds->max.x * 1.25f * gCollYawCos + gCollBounds->max.z * 1.1f * gCollYawSin;
            gCollPoints[1].z = gCollBounds->max.x * 1.25f * -gCollYawSin + gCollBounds->max.z * 1.1f * gCollYawCos;
            gCollPoints[2].x = gCollBounds->max.x * 1.25f * gCollYawCos + gCollBounds->min.z * 1.1f * gCollYawSin;
            gCollPoints[2].z = gCollBounds->max.x * 1.25f * -gCollYawSin + gCollBounds->min.z * 1.1f * gCollYawCos;
            gCollPoints[3].x = gCollBounds->min.x * 1.25f * gCollYawCos + gCollBounds->min.z * 1.1f * gCollYawSin;
            gCollPoints[3].z = gCollBounds->min.x * 1.25f * -gCollYawSin + gCollBounds->min.z * 1.1f * gCollYawCos;
            gCollTmp6 = gCollPoints[1].x - gCollPoints[0].x;
            gCollTmp7 = gCollPoints[1].z - gCollPoints[0].z;
            ready = 1;
            gCollTmp8 = gCollPoints[3].x - gCollPoints[0].x;
            gCollTmp9 = gCollPoints[3].z - gCollPoints[0].z;
            if (gCollTmp6 != 0.0f) {
                gCollTmp17 = FloatRecipSafe(gCollTmp9 * gCollTmp6 - gCollTmp8 * gCollTmp7);
            } else {
                gCollTmp17 = FloatRecipSafe(gCollTmp8);
            }
            if (gCollTmp8 == 0.0f) {
                gCollTmp16 = FloatRecipSafe(gCollTmp6);
            } else {
                gCollTmp16 = FloatRecipSafe(gCollTmp9 * gCollTmp6 - gCollTmp8 * gCollTmp7);
            }
            gCollTmp10 = gCollPoints[3].x - gCollPoints[2].x;
            gCollTmp11 = gCollPoints[3].z - gCollPoints[2].z;
            gCollTmp12 = gCollPoints[1].x - gCollPoints[2].x;
            gCollTmp13 = gCollPoints[1].z - gCollPoints[2].z;
            if (gCollTmp10 != 0.0f) {
                gCollTmp19 = FloatRecipSafe(gCollTmp13 * gCollTmp10 - gCollTmp12 * gCollTmp11);
            } else {
                gCollTmp19 = FloatRecipSafe(gCollTmp12);
            }
            if (gCollTmp12 == 0.0f) {
                gCollTmp18 = FloatRecipSafe(gCollTmp10);
            } else {
                gCollTmp18 = FloatRecipSafe(gCollTmp13 * gCollTmp10 - gCollTmp12 * gCollTmp11);
            }
        }
        gCollTmp4 = dx - gCollPoints[0].x;
        gCollTmp5 = dz - gCollPoints[0].z;
        if (gCollTmp6 == 0.0f) {
            gCollTmp15 = gCollTmp4 * gCollTmp17;
        } else {
            gCollTmp15 = (gCollTmp5 * gCollTmp6 - gCollTmp4 * gCollTmp7) * gCollTmp17;
        }
        if (gCollTmp8 == 0.0f) {
            gCollTmp14 = gCollTmp4 * gCollTmp16;
        } else {
            gCollTmp14 = (gCollTmp9 * gCollTmp4 - gCollTmp8 * gCollTmp5) * gCollTmp16;
        }
        if (gCollTmp15 < 0.0f || gCollTmp14 < 0.0f || gCollTmp15 > 1.0f || gCollTmp14 > 1.0f) {
            gCollTmp4 = dx - gCollPoints[2].x;
            gCollTmp5 = dz - gCollPoints[2].z;
            if (gCollTmp10 == 0.0f) {
                gCollTmp15 = gCollTmp4 * gCollTmp19;
            } else {
                gCollTmp15 = (gCollTmp5 * gCollTmp10 - gCollTmp4 * gCollTmp11) * gCollTmp19;
            }
            if (gCollTmp12 == 0.0f) {
                gCollTmp14 = gCollTmp4 * gCollTmp18;
            } else {
                gCollTmp14 = (gCollTmp13 * gCollTmp4 - gCollTmp12 * gCollTmp5) * gCollTmp18;
            }
            if (gCollTmp15 < 0.0f || gCollTmp14 < 0.0f || gCollTmp15 > 1.0f || gCollTmp14 > 1.0f) {
                continue;
            }
        }
        pushScale = (2.25f - racer->params->bumpWeight) * -0.15f;
        result = 4;
        gCollTmp14 = pushScale;
        if (racer->helmetValue != 0) {
            gCollTmp14 = pushScale * 0.5f;
        }
        gCollVelDelta.x = racer->vel.x * gCollTmp14;
        gCollVelDelta.z = racer->vel.z * gCollTmp14;
        racer->vel.x += gCollVelDelta.x;
        racer->vel.z += gCollVelDelta.z;
        tag = (gCollSection << 16) | 0x8000 | (left << 24);
        left = 0;
        racer->accel.x = gCollVelDelta.x;
        racer->accel.z = gCollVelDelta.z;
        for (j = 0; j < gNumPlayers; j++) {
            sectionGap = gCollSection - gWindowBackEndId[j];
            sectionGap = (sectionGap < 0) ? sectionGap + gTrackSectionCount : sectionGap;
            if (gWindowAheadCount[j] + gWindowBackCount[j] >= sectionGap) {
                left = j + 1;
                break;
            }
        }
        if (left != 0) {
            for (pobj = gPropObjList; pobj != 0; pobj = pobj->listNext) {
                if (pobj->tag == tag) {
                    break;
                }
            }
            if (pobj != 0) {
                if (pobj->flags & 4) {
                    task = TaskCreateRaw(PropFallTask, 0x2800);
                } else {
                    task = TaskCreateRaw(PropFallAngledTask, 0x2800);
                }
                if (task != 0) {
                    gPropKnockedBits[(u32)id >> 5] |= 1 << (id & 0x1F);
                    task->obj = pobj;
                    task->u18.angle = racer->heading;
                    pobj->task = (struct SceneTask *)task;
                    pobj->flags |= gObjFlagHasTask;
                } else {
                    PropMarkKnocked(prop->kind, racer->heading);
                }
                if (racer->flags & 2) {
                    id = pobj->kind & gLow16Mask;
                    if ((u32)id < 13) {
                        RumbleRacerShort(racer);
                        SoundPlayAtPlayerBody(gPropHitSounds[id], gCollObj, 0xFF);
                    }
                }
                continue;
            }
        }
        PropMarkKnocked(prop->kind, racer->heading);
    }
    return result;
}

/* Prop collision for a racer (9,140 bytes): first the posts flagged
 * gObjFlagRound (round footprint, then the two-triangle test of the car's
 * footprint, push-out and sounds/sparks), then the fences (line segments
 * tested against the car's corners in two passes). Matching notes:
 * - The car-footprint corners are read through gCollPoints, not as word symbols:
 *   gCollPoints[2].x etc. (one object): the shared base register changes
 *   loop 1's movables so 1.0 stays inline and 0.15/31.288889 are hoisted.
 * - RandSignedA takes no arguments (random sample); a stray argument
 *   left a redundant `move a0` in a jal slot.
 * - Header: `count = *cursor++; cursor += 2; prop = (TrackItem *)(cursor + 1); ...;
 *   i = *cursor - i;` (retail cursor += 12, prop = cursor + 4, load *cursor into a temp).
 *   Loop 2's header advances cursor by 3 after count (prop = base + 28; the old
 *   draft used + 32) and sums its second count in its own local b2, so b
 *   is block-local and takes v1, leaving a0 to cursor.
 * - The sound search is a goto-written list walk: as a for loop its refs
 *   are weighted by loop depth and pobj outranks kind for s0 (retail kind
 *   s0, pobj s1).
 * - Radius test through len (`len = radius; len += D; len *= len;`), as
 *   in loop 2.
 * - |gCollTmp2| in the corner passes: the then-arm reads E4 into t first
 *   and takes |E8| through a pass-local variable (e8a / e8c), the else-arm
 *   through e8b; this gives retail's E8 load register and copy.
 * - Pass 2's first arm is `if (DOT >= 0.0f) goto hit; continue;` (the
 *   conditional jump around the continue is not inverted), as in
 *   8000DA7C's `goto hit`; `if (gCollTmp3 > gCollTmp2)` loads EC first.
 * - gCollTmp18 is a conditional expression of the two FloatRecipSafe
 *   calls: one more RTL insn in loop 1 makes the int-truncated allocation
 *   priorities of 0.15 and 31.288889 tie, so 0.15 gets f28 as retail.
 */

#define DOT (gCollPoints[0].x * gCollPoints[1].x + gCollPoints[0].z * gCollPoints[1].z)

/* Collide the racer at `pos` with the solid track props: first the props
   flagged gObjFlagRound (round posts, tested against the car's footprint),
   then the fences (line segments tested against the car's corners). */
s32 RacerCollideProps(Racer *racer, RacerVec3 *pos)
{
    float reach;
    float e8c;
    float e8a;
    float e8b;
    float blend2;
    float blend;
    s32 count;
    s32 *cursor;
    s32 kind;
    SceneModel *model;
    SceneObject *pobj;
    s32 result;
    SceneTask *debris; /* the hit effect's motion task */
    RacerVec3 *vert;
    s32 ready;
    SceneObject *spark;
    float dz;
    s32 n1;
    s32 n2;
    TrackItem *prop;
    s32 i;
    s32 j;
    s32 d;
    s32 angle;
    s32 b;
    s32 b2;
    u32 tag;
    float dx;
    s32 hits;
    float len;
    float scale;
    float t;

    result = 0;
    ready = 0;
    cursor = gCollSectionProps;
    i = *cursor++;
    b = *cursor++;
    d = *cursor++;
    count = *cursor++;
    cursor += 2;
    prop = (TrackItem *)(cursor + 1);
    i += b;
    i += d;
    prop += i;
    i = *cursor - i;
    for (count--; count != -1; prop++, count--) {
        i--;
        if (!(prop->flags & gObjFlagRound)) {
            continue;
        }
        dz = prop->pos.z - pos->z;
        model = prop->model;
        dx = prop->pos.x - pos->x;
        len = model->radius;
        len += gCollRadius;
        len *= len;
        if (len <= dz * dz + dx * dx) {
            continue;
        }
        if (pos->y + gCollBounds->min.y * 1.5f > prop->pos.y + model->max.y) {
            continue;
        }
        if (!ready) {
            gCollPoints[0].x = gCollBounds->min.x * gCollYawCos + gCollBounds->max.z * 0.95f * gCollYawSin;
            gCollPoints[0].z = gCollBounds->min.x * -gCollYawSin + gCollBounds->max.z * 0.95f * gCollYawCos;
            gCollPoints[1].x = gCollBounds->max.x * gCollYawCos + gCollBounds->max.z * 0.95f * gCollYawSin;
            gCollPoints[1].z = gCollBounds->max.x * -gCollYawSin + gCollBounds->max.z * 0.95f * gCollYawCos;
            gCollPoints[2].x = gCollBounds->max.x * gCollYawCos + gCollBounds->min.z * 0.95f * gCollYawSin;
            gCollPoints[2].z = gCollBounds->max.x * -gCollYawSin + gCollBounds->min.z * 0.95f * gCollYawCos;
            gCollPoints[3].x = gCollBounds->min.x * gCollYawCos + gCollBounds->min.z * 0.95f * gCollYawSin;
            gCollPoints[3].z = gCollBounds->min.x * -gCollYawSin + gCollBounds->min.z * 0.95f * gCollYawCos;
            gCollTmp6 = gCollPoints[1].x - gCollPoints[0].x;
            gCollTmp7 = gCollPoints[1].z - gCollPoints[0].z;
            ready = 1;
            gCollTmp8 = gCollPoints[3].x - gCollPoints[0].x;
            gCollTmp9 = gCollPoints[3].z - gCollPoints[0].z;
            if (gCollTmp6 == 0.0f) {
                gCollTmp17 = FloatRecipSafe(gCollTmp8);
            } else {
                gCollTmp17 = FloatRecipSafe(gCollTmp9 * gCollTmp6 - gCollTmp8 * gCollTmp7);
            }
            if (gCollTmp8 == 0.0f) {
                gCollTmp16 = FloatRecipSafe(gCollTmp6);
            } else {
                gCollTmp16 = FloatRecipSafe(gCollTmp9 * gCollTmp6 - gCollTmp8 * gCollTmp7);
            }
            gCollTmp10 = gCollPoints[3].x - gCollPoints[2].x;
            gCollTmp11 = gCollPoints[3].z - gCollPoints[2].z;
            gCollTmp12 = gCollPoints[1].x - gCollPoints[2].x;
            gCollTmp13 = gCollPoints[1].z - gCollPoints[2].z;
            if (gCollTmp10 != 0.0f) {
                gCollTmp19 = FloatRecipSafe(gCollTmp13 * gCollTmp10 - gCollTmp12 * gCollTmp11);
            } else {
                gCollTmp19 = FloatRecipSafe(gCollTmp12);
            }
            gCollTmp18 = (gCollTmp12 == 0.0f) ? FloatRecipSafe(gCollTmp10) : FloatRecipSafe(gCollTmp13 * gCollTmp10 - gCollTmp12 * gCollTmp11);
        }
        gCollTmp4 = dx - gCollPoints[0].x;
        gCollTmp5 = dz - gCollPoints[0].z;
        if (gCollTmp6 == 0.0f) {
            gCollTmp15 = gCollTmp4 * gCollTmp17;
        } else {
            gCollTmp15 = (gCollTmp5 * gCollTmp6 - gCollTmp4 * gCollTmp7) * gCollTmp17;
        }
        if (gCollTmp8 == 0.0f) {
            gCollTmp14 = gCollTmp4 * gCollTmp16;
        } else {
            gCollTmp14 = (gCollTmp9 * gCollTmp4 - gCollTmp8 * gCollTmp5) * gCollTmp16;
        }
        if (gCollTmp15 < 0.0f || gCollTmp14 < 0.0f || gCollTmp15 > 1.0f || gCollTmp14 > 1.0f) {
            gCollTmp4 = dx - gCollPoints[2].x;
            gCollTmp5 = dz - gCollPoints[2].z;
            if (gCollTmp10 == 0.0f) {
                gCollTmp15 = gCollTmp4 * gCollTmp19;
            } else {
                gCollTmp15 = (gCollTmp5 * gCollTmp10 - gCollTmp4 * gCollTmp11) * gCollTmp19;
            }
            if (gCollTmp12 == 0.0f) {
                gCollTmp14 = gCollTmp4 * gCollTmp18;
            } else {
                gCollTmp14 = (gCollTmp13 * gCollTmp4 - gCollTmp12 * gCollTmp5) * gCollTmp18;
            }
            if (gCollTmp15 < 0.0f || gCollTmp14 < 0.0f || gCollTmp15 > 1.0f || gCollTmp14 > 1.0f) {
                continue;
            }
        }
        result = 8;
        if (racer->speed < 70.4f) {
            gCollVelDelta.x = -((racer->vel.x < 0.0f ? -racer->vel.x : racer->vel.x) * 0.15f + 31.288889f) * AngleSinCosLerp(AngleAtan2Lerp(dx, dz), &gCollVelDelta.z);
            gCollVelDelta.z = gCollVelDelta.z * -((racer->vel.z < 0.0f ? -racer->vel.z : racer->vel.z) * 0.15f + 31.288889f);
            gCollVelDelta.x -= racer->vel.x;
            gCollVelDelta.z -= racer->vel.z;
        } else {
            if (racer->roadPos < 0.5f) {
                dx = gPathEdgeB[racer->pathPoint].x - pos->x;
                dz = gPathEdgeB[racer->pathPoint].z - pos->z;
            } else {
                dx = gPathEdgeA[racer->pathPoint].x - pos->x;
                dz = gPathEdgeA[racer->pathPoint].z - pos->z;
            }
            gCollVelDelta.x = AngleSinCosLerp(AngleAtan2Lerp(dx, dz), &gCollVelDelta.z) * 70.4f;
            gCollVelDelta.z *= 70.4f;
            gCollVelDelta.x -= racer->vel.x;
            gCollVelDelta.z -= racer->vel.z;
            if (racer->angVel.y >= 0.0f) {
                racer->angVel.y = 0.36f;
            } else {
                racer->angVel.y = -0.36f;
            }
            RacerStartSpinOut(racer, 1);
        }
        tag = (gCollSection << 16) | 0x8000 | (i << 24);
        i = 0;
        for (j = 0; j < gNumPlayers; j++) {
            d = gCollSection - gWindowBackEndId[j];
            d = (d < 0) ? d + gTrackSectionCount : d;
            if (gWindowAheadCount[j] + gWindowBackCount[j] >= d) {
                i = j + 1;
                break;
            }
        }
        if (i != 0) {
            pobj = gPropObjList;
            if (pobj != 0) {
            find:
                if (pobj->tag != tag) {
                    pobj = pobj->listNext;
                    if (pobj != 0) {
                        goto find;
                    }
                }
            }
            if (pobj != 0) {
                kind = pobj->kind & gLow16Mask;
                if (racer->flags & 2) {
                    if ((u32)kind < 13) {
                        SoundPlayAtPlayerBody(gPropHitSounds[kind], gCollObj, 0xFF);
                    }
                    if (racer->flags & 2) {
                        spark = ObjSpawnDropAt(&gHitEffectTemplate, gCollSection, pobj);
                        if (spark != 0) {
                            spark->tag = (gCollSection << 16) | 0x8000;
                            debris = spark->task;
                            if (debris != 0) {
                                debris->vel[0] = racer->vel.x * 0.9f;
                                debris->vel[1] = racer->vel.y * 0.9f;
                                debris->vel[2] = racer->vel.z * 0.9f;
                            }
                        }
                    }
                }
                if (kind == 9) {
                    spark = ObjSpawnDropAt(&gProp9HitTemplate, gCollSection, pobj);
                    if (spark != 0) {
                        spark->pos.y += 96.0f;
                        debris = spark->task;
                        if (debris != 0) {
                            debris->vel[0] = racer->vel.x * 0.8f;
                            debris->vel[1] = 7.822222f;
                            debris->vel[2] = racer->vel.z * 0.8f;
                            spark->pos.x += gFrameTicks * debris->vel[0];
                            spark->pos.y += gFrameTicks * debris->vel[1];
                            spark->pos.z += gFrameTicks * debris->vel[2];
                        }
                    }
                }
                if (!(prop->flags & gObjFlagBreakable)) {
                    RacerHitObjStub(pobj, racer);
                }
            }
        }
        racer->vel.x += gCollVelDelta.x;
        racer->vel.z += gCollVelDelta.z;
        racer->accel.x = gCollVelDelta.x;
        racer->accel.z = gCollVelDelta.z;
        if ((gCollTmp14 = racer->vel.x * racer->vel.x + racer->vel.z * racer->vel.z) < 1529.679f) {
            RacerStartRecovery(racer, 0x1E);
        } else if (racer->flags & 2) {
            SoundPlayInOwnSlot(RandSignedA() > 0.0f ? 0x501 : 0x525);
        }
    }

    ready = 0;
    cursor = gCollSectionProps;
    i = *cursor++;
    b2 = *cursor++;
    n2 = *cursor++;
    count = *cursor++;
    cursor += 3;
    prop = (TrackItem *)cursor;
    i += b2;
    i += n2;
    prop += i;
    for (count--; count != -1; prop++, count--) {
        if (prop->flags & gObjFlagRound) {
            continue;
        }
        len = prop->pos.x;
        reach = prop->pos.z;
        dx = len - racer->pos.x;
        dz = reach - racer->pos.z;
        if (dx * racer->vel.x + dz * racer->vel.z < 0.0f) {
            continue;
        }
        dx = len - pos->x;
        len = prop->model->max.x * 0.9f;
        len += gCollRadius;
        dz = reach - pos->z;
        if (gTrack == 1) {
            len *= 1.2f;
        }
        len *= len;
        if (len <= dz * dz + dx * dx) {
            continue;
        }
        if (pos->y + gCollBounds->min.y * 1.5f > prop->pos.y + prop->model->max.y) {
            continue;
        }
        if (!ready) {
            gXformVertsPtr[0].x = gCollBounds->max.x;
            gXformVertsPtr[0].y = 0.0f;
            gXformVertsPtr[0].z = gCollBounds->max.z;
            gXformVertsPtr[1].x = gCollBounds->min.x;
            gXformVertsPtr[1].y = 0.0f;
            gXformVertsPtr[1].z = gCollBounds->max.z;
            gXformVertsPtr[2].x = gCollBounds->max.x;
            gXformVertsPtr[2].y = 0.0f;
            gXformVertsPtr[2].z = gCollBounds->min.z;
            gXformVertsPtr[3].x = gCollBounds->min.x;
            gXformVertsPtr[3].y = 0.0f;
            gXformVertsPtr[3].z = gCollBounds->min.z;
            MtxEuler(gCollObj->angle, gScratchMtx->m);
            ready = 1;
            MtxRotateVecs(gXformVertsPtr, gScratchMtx->m[0], gSubXformVertsPtr, 4);
        }
        if ((prop->flags & 1) || gTrack == 1) {
            gCollPoints[3].x = prop->model->min.x + prop->pos.x;
            gCollPoints[3].z = prop->model->min.z + prop->pos.z;
            gCollPoints[2].x = prop->model->max.x + prop->pos.x;
            gCollPoints[2].z = prop->model->max.z + prop->pos.z;
        } else {
            s32 ang[3];

            ang[0] = 0;
            ang[1] = prop->yaw;
            ang[2] = 0;
            MtxEuler(ang, (float (*)[4])gCollPropMtxPtr); /* a 3x4 matrix */
            gCollPoints[3].x = prop->model->min.x * gCollPropMtxPtr[0] + prop->model->min.y * gCollPropMtxPtr[1] + prop->pos.x;
            gCollPoints[3].z = prop->model->min.x * gCollPropMtxPtr[8] + prop->model->min.y * gCollPropMtxPtr[9] + prop->pos.z;
            gCollPoints[2].x = prop->model->max.x * gCollPropMtxPtr[0] + prop->model->min.y * gCollPropMtxPtr[1] + prop->pos.x;
            gCollPoints[2].z = prop->model->max.x * gCollPropMtxPtr[8] + prop->model->min.y * gCollPropMtxPtr[9] + prop->pos.z;
        }
        gCollPoints[0].x = gCollPoints[2].x - gCollPoints[3].x;
        gCollPoints[0].z = gCollPoints[2].z - gCollPoints[3].z;
        scale = FloatRecipSafe(prop->model->max.x - prop->model->min.x);
        gCollPoints[0].x *= scale;
        gCollPoints[0].z *= scale;
        hits = 0;
        n1 = -1;
        gCollPoints[1].x = gCollObj->pos.x - gCollPoints[3].x;
        gCollPoints[1].z = gCollObj->pos.z - gCollPoints[3].z;
        gCollTmp15 = scale;
        gCollVelDelta.x = 0.0f;
        gCollVelDelta.z = 0.0f;
        gCollSpinImpulse.x = 0.0f;
        gCollSpinImpulse.y = 0.0f;
        gCollSpinImpulse.z = 0.0f;
        gCollTmp2 = -1.0f;
        gCollTmp0 = gCollPoints[0].z * gCollPoints[1].x - gCollPoints[0].x * gCollPoints[1].z;
        for (i = 0; i < 2; i++) {
            vert = &gSubXformVertsPtr[i];
            gCollPoints[1].x = vert->x + pos->x - gCollPoints[3].x;
            gCollPoints[1].z = vert->z + pos->z - gCollPoints[3].z;
            gCollTmp1 = gCollPoints[0].z * gCollPoints[1].x - gCollPoints[0].x * gCollPoints[1].z;
            if ((gCollTmp1 < 0.0f) != (gCollTmp0 < 0.0f)) {
                if (DOT <= 0.0f && gTrack != 1) {
                    gCollPoints[1].x = (vert + 2)->x + pos->x - gCollPoints[3].x;
                    gCollPoints[1].z = (vert + 2)->z + pos->z - gCollPoints[3].z;
                    if (!(DOT >= 0.0f)) {
                        gCollPoints[1].x = vert->x + pos->x - gCollPoints[2].x;
                        gCollPoints[1].z = vert->z + pos->z - gCollPoints[2].z;
                        if (!(DOT >= 0.0f)) {
                            gCollPoints[1].x = (vert + 2)->x + pos->x - gCollPoints[3].x;
                            gCollPoints[1].z = (vert + 2)->z + pos->z - gCollPoints[3].z;
                            if (!(DOT <= 0.0f)) {
                                gCollPoints[1].x = (vert + 2)->x + pos->x - gCollPoints[2].x;
                                gCollPoints[1].z = (vert + 2)->z + pos->z - gCollPoints[2].z;
                            }
                        }
                        continue;
                    }
                }
                gCollTmp1 = (gCollTmp1 < 0.0f) ? -gCollTmp1 : gCollTmp1;
                if (gCollTmp2 < gCollTmp1) {
                    gCollTmp2 = gCollTmp1;
                    n1 = i;
                }
            }
        }
        if (n1 >= 0) {
            gCollRelVel.x = racer->vel.x + gSubXformVertsPtr[n1].z * racer->angVel.y + gSubXformVertsPtr[n1].y * racer->angVel.z;
            gCollTmp1 = (gCollPoints[0].x * dz - gCollPoints[0].z * dx) * gCollTmp15;
            gCollRelVel.z = racer->vel.z - gSubXformVertsPtr[n1].x * racer->angVel.y - gSubXformVertsPtr[n1].y * racer->angVel.x;
            angle = AngleAtan2(gCollRelVel.x, gCollRelVel.z);
            b = AngleAtan2(gCollPoints[0].x, gCollPoints[0].z);
            if (b - angle < 0) {
                b -= 0x80000000;
            }
            gCollPoints[1].x = AngleSinCosLerp(b + 0x40000000, &gCollPoints[1].z);
            if (!((gCollTmp14 = gCollRelVel.x * gCollPoints[1].x + gCollRelVel.z * gCollPoints[1].z) > 0.0f)) {
                result = 8;
                hits++;
                if ((gCollTmp1 < 0.0f) != (gCollTmp2 < 0.0f)) {
                    t = gCollTmp1;
                    e8a = gCollTmp2;
                    if (e8a < 0.0f) {
                        e8a = -e8a;
                    }
                    gCollTmp2 = e8a;
                    if (t < 0.0f) {
                        t = -t;
                    }
                    gCollTmp1 = t + gCollTmp2;
                } else {
                    t = gCollTmp2 - gCollTmp1;
                    if (t < 0.0f) {
                        t = -t;
                    }
                    gCollTmp1 = t;
                    e8b = gCollTmp2;
                    if (e8b < 0.0f) {
                        e8b = -e8b;
                    }
                    gCollTmp2 = e8b;
                }
                gCollPosFix.x = gCollTmp2 * gCollPoints[1].x;
                gCollPosFix.z = gCollTmp2 * gCollPoints[1].z;
                gCollTmp3 = gCollTmp2;
                if (racer->flags & 2) {
                    spark = ObjSpawnDropAt(&gHitEffectTemplate, gCollSection, gCollObj);
                    if (spark != 0) {
                        spark->tag = (gCollSection << 16) | 0x8000;
                        spark->pos.x = gSubXformVertsPtr[n1].x + gCollPosFix.x;
                        spark->pos.y = gSubXformVertsPtr[n1].y;
                        spark->pos.z = gSubXformVertsPtr[n1].z + gCollPosFix.z;
                        debris = spark->task;
                        if (debris != 0) {
                            debris->vel[0] = racer->vel.x * 0.9f;
                            debris->vel[1] = racer->vel.y * 0.9f;
                            debris->vel[2] = racer->vel.z * 0.9f;
                        }
                    }
                }
                gCollTmp4 = gCollPoints[1].x * 23.466667f;
                gCollTmp5 = gCollPoints[1].z * 23.466667f;
                gCollPoints[1].x *= -gCollTmp14;
                gCollPoints[1].z *= -gCollTmp14;
                len = sqrtf(gCollRelVel.x * gCollRelVel.x + gCollRelVel.z * gCollRelVel.z);
                gCollTmp14 = len * 0.0036525426f;
                if (gCollTmp14 > 1.0f) {
                    gCollTmp14 = 1.0f;
                }
                blend = (1.0f - gCollTmp14) * 0.25f + 0.15f;
                gCollRelVel.x = (gCollPoints[1].x + gCollPoints[1].x + gCollRelVel.x) * blend + gCollTmp4;
                gCollRelVel.z = (gCollPoints[1].z + gCollPoints[1].z + gCollRelVel.z) * blend + gCollTmp5;
                gCollVelDelta.x += gCollRelVel.x;
                gCollVelDelta.z += gCollRelVel.z;
                gCollPoints[1].x = gCollRelVel.x * gCollRacerMtx->m[0][0] + gCollRelVel.z * gCollRacerMtx->m[2][0];
                gCollPoints[1].y = gCollRelVel.x * gCollRacerMtx->m[0][1] + gCollRelVel.z * gCollRacerMtx->m[2][1];
                gCollPoints[1].z = gCollRelVel.x * gCollRacerMtx->m[0][2] + gCollRelVel.z * gCollRacerMtx->m[2][2];
                gCollSpinImpulse.x += (gCollPoints[1].y * gXformVertsPtr[n1].z - gCollPoints[1].z * gXformVertsPtr[n1].y) * racer->params->bodyMass * racer->params->invInertiaX;
                gCollTmp14 = blend;
                gCollSpinImpulse.y += (gCollPoints[1].x * gXformVertsPtr[n1].z - gCollPoints[1].z * gXformVertsPtr[n1].x) * racer->params->bodyMass * racer->params->invInertiaY;
                gCollSpinImpulse.z += (gCollPoints[1].x * gXformVertsPtr[n1].y - gCollPoints[1].y * gXformVertsPtr[n1].x) * racer->params->bodyMass * racer->params->invInertiaZ;
            }
        }
        n1 = -1;
        gCollTmp2 = -1.0f;
        for (i = 2; i < 4; i++) {
            vert = &gSubXformVertsPtr[i];
            gCollPoints[1].x = vert->x + pos->x - gCollPoints[3].x;
            gCollPoints[1].z = vert->z + pos->z - gCollPoints[3].z;
            gCollTmp1 = gCollPoints[0].z * gCollPoints[1].x - gCollPoints[0].x * gCollPoints[1].z;
            if ((gCollTmp1 < 0.0f) != (gCollTmp0 < 0.0f)) {
                if (DOT <= 0.0f) {
                    gCollPoints[1].x = (&gSubXformVertsPtr[i ^ 1])->x + pos->x - gCollPoints[3].x;
                    gCollPoints[1].z = (&gSubXformVertsPtr[i ^ 1])->z + pos->z - gCollPoints[3].z;
                    if (DOT >= 0.0f) {
                        goto hit;
                    }
                    continue;
                } else {
                    gCollPoints[1].x = vert->x + pos->x - gCollPoints[2].x;
                    gCollPoints[1].z = vert->z + pos->z - gCollPoints[2].z;
                    if (DOT >= 0.0f) {
                        continue;
                    }
                    gCollPoints[1].x = (vert - 2)->x + pos->x - gCollPoints[3].x;
                    gCollPoints[1].z = (vert - 2)->z + pos->z - gCollPoints[3].z;
                    if (DOT <= 0.0f) {
                        continue;
                    }
                    gCollPoints[1].x = (vert - 2)->x + pos->x - gCollPoints[2].x;
                    gCollPoints[1].z = (vert - 2)->z + pos->z - gCollPoints[2].z;
                    if (DOT >= 0.0f) {
                        continue;
                    }
                }
            hit:
                gCollTmp1 = (gCollTmp1 < 0.0f) ? -gCollTmp1 : gCollTmp1;
                if (gCollTmp2 < gCollTmp1) {
                    gCollTmp2 = gCollTmp1;
                    n1 = i;
                }
            }
        }
        if (n1 >= 0) {
            gCollRelVel.x = racer->vel.x + gSubXformVertsPtr[n1].z * racer->angVel.y + gSubXformVertsPtr[n1].y * racer->angVel.z;
            gCollTmp1 = (gCollPoints[0].x * dz - gCollPoints[0].z * dx) * gCollTmp15;
            gCollRelVel.z = racer->vel.z - gSubXformVertsPtr[n1].x * racer->angVel.y - gSubXformVertsPtr[n1].y * racer->angVel.x;
            angle = AngleAtan2(gCollRelVel.x, gCollRelVel.z);
            b = AngleAtan2(gCollPoints[0].x, gCollPoints[0].z);
            if (b - angle < 0) {
                b -= 0x80000000;
            }
            gCollPoints[3].x = AngleSinCosLerp(b + 0x40000000, &gCollPoints[3].z);
            if (!((gCollTmp14 = gCollRelVel.x * gCollPoints[3].x + gCollRelVel.z * gCollPoints[3].z) > 0.0f)) {
                result = 0x200;
                hits++;
                if ((gCollTmp1 < 0.0f) != (gCollTmp2 < 0.0f)) {
                    t = gCollTmp1;
                    e8c = gCollTmp2;
                    if (e8c < 0.0f) {
                        e8c = -e8c;
                    }
                    gCollTmp2 = e8c;
                    if (t < 0.0f) {
                        t = -t;
                    }
                    gCollTmp1 = t + gCollTmp2;
                } else {
                    t = gCollTmp2 - gCollTmp1;
                    if (t < 0.0f) {
                        t = -t;
                    }
                    gCollTmp1 = t;
                    e8b = gCollTmp2;
                    if (e8b < 0.0f) {
                        e8b = -e8b;
                    }
                    gCollTmp2 = e8b;
                }
                if (gCollTmp3 > gCollTmp2) {
                    gCollPosFix.x = gCollTmp2 * gCollPoints[3].x;
                    gCollPosFix.z = gCollTmp2 * gCollPoints[3].z;
                }
                gCollPoints[1].x = -gCollTmp14 * gCollPoints[3].x;
                gCollPoints[1].z = -gCollTmp14 * gCollPoints[3].z;
                len = sqrtf(gCollRelVel.x * gCollRelVel.x + gCollRelVel.z * gCollRelVel.z);
                gCollTmp14 = len * 0.0036525426f;
                if (gCollTmp14 > 1.0f) {
                    gCollTmp14 = 1.0f;
                }
                blend2 = (1.0f - gCollTmp14) * 0.25f + 0.15f;
                gCollRelVel.x = (gCollPoints[1].x + gCollPoints[1].x + gCollRelVel.x) * blend2 + gCollPoints[3].x * 23.466667f;
                gCollRelVel.z = (gCollPoints[1].z + gCollPoints[1].z + gCollRelVel.z) * blend2 + gCollPoints[3].z * 23.466667f;
                gCollVelDelta.x += gCollRelVel.x;
                gCollVelDelta.z += gCollRelVel.z;
                gCollPoints[3].x = gCollRelVel.x * gCollRacerMtx->m[0][0] + gCollRelVel.z * gCollRacerMtx->m[2][0];
                gCollPoints[3].y = gCollRelVel.x * gCollRacerMtx->m[0][1] + gCollRelVel.z * gCollRacerMtx->m[2][1];
                gCollPoints[3].z = gCollRelVel.x * gCollRacerMtx->m[0][2] + gCollRelVel.z * gCollRacerMtx->m[2][2];
                gCollSpinImpulse.x += (gCollPoints[3].y * gXformVertsPtr[n1].z - gCollPoints[3].z * gXformVertsPtr[n1].y) * racer->params->bodyMass * racer->params->invInertiaX;
                gCollTmp14 = blend2;
                gCollSpinImpulse.y += (gCollPoints[3].x * gXformVertsPtr[n1].z - gCollPoints[3].z * gXformVertsPtr[n1].x) * racer->params->bodyMass * racer->params->invInertiaY;
                gCollSpinImpulse.z += (gCollPoints[3].x * gXformVertsPtr[n1].y - gCollPoints[3].y * gXformVertsPtr[n1].x) * racer->params->bodyMass * racer->params->invInertiaZ;
            }
        }
        if (hits != 0) {
            gCollVelDelta.x -= racer->vel.x;
            gCollVelDelta.z -= racer->vel.z;
            racer->pos.x += gCollPosFix.x;
            racer->pos.z += gCollPosFix.z;
            if (gCollSpinImpulse.y > 0.15f) {
                gCollSpinImpulse.y = 0.15f;
            } else if (gCollSpinImpulse.y < -0.15f) {
                gCollSpinImpulse.y = -0.15f;
            }
            racer->angVel.x += gCollSpinImpulse.x * 0.15f;
            racer->angVel.y += gCollSpinImpulse.y * 0.2f;
            racer->angVel.z += gCollSpinImpulse.z * 0.15f;
            if (racer->flags & 2) {
                kind = prop->kind & gLow16Mask;
                if ((u32)kind < 13) {
                    SoundPlayAtPlayerBody(gPropHitSounds[kind], gCollObj, 0xFF);
                }
            }
            racer->vel.x += gCollVelDelta.x;
            racer->vel.z += gCollVelDelta.z;
            racer->accel.x = gCollVelDelta.x;
            racer->accel.z = gCollVelDelta.z;
            if (racer->roadPos < 0.5f) {
                dx = gPathEdgeB[racer->pathPoint + 3].x;
                dz = gPathEdgeB[racer->pathPoint + 3].z;
                racer->angVel.y = -0.36f;
            } else {
                dx = gPathEdgeA[racer->pathPoint + 3].x;
                dz = gPathEdgeA[racer->pathPoint + 3].z;
                racer->angVel.y = 0.36f;
            }
            angle = AngleAtan2Lerp(dx - racer->pos.x, dz - racer->pos.z);
            gCollTmp0 = racer->speed * 0.33f + 31.288889f;
            racer->vel.x = gCollTmp0 * AngleSinCosLerp(angle, &racer->vel.z);
            racer->vel.z = racer->vel.z * gCollTmp0;
            break;
        }
    }
    return result;
}

/* Project the knock velocity vel and the offset (bx, by, bz) onto gScratchMtx's
   first and third columns and return the cross term (vel.x bz - vel.z bx)
   scaled by 6.8356525e8 / radius^2: the spin rate of a knocked object. */
float ObjKnockSpinRate(float *vel, float bx, float by, float bz, float radius)
{
    float *mtx = gScratchMtx->m[0];

    gCollVelDelta.x = vel[0] * mtx[0] + vel[1] * mtx[4] + vel[2] * mtx[8];
    gCollVelDelta.z = vel[0] * mtx[2] + vel[1] * mtx[6] + vel[2] * mtx[10];
    gCollTmp4 = bx * mtx[0] + by * mtx[4] + bz * mtx[8];
    gCollTmp5 = bx * mtx[2] + by * mtx[6] + bz * mtx[10];
    return FloatRecipSafe(radius * radius) * 683565248.0f * (gCollVelDelta.x * gCollTmp5 - gCollVelDelta.z * gCollTmp4);
}

/* Trackside object collisions. Keys: spark pieces and their motion tasks
 * use the same SceneObject/SceneTask types; the task motion is written
 * through a float pointer (stores invalidate the scalar globals, so they are
 * reloaded); the per-kind tables are const (their loads may move above the
 * motion stores); `kind` also holds the lap byte and the count/angle in the
 * boxed-object path; the +/-0.5 rounding is an if/else with a store per arm. */

/* Collide the racer at `pos` with the trackside objects of this lap: boxed
   objects are tested in their own frame, the others against the car's
   footprint. A hit knocks the object away (or breaks it into pieces) and
   slows the racer. Returns 0x20 or 0x10 for the last hit, else 0. */
s32 RacerCollideObjects(Racer *racer, RacerVec3 *pos)
{
    s32 count;
    s32 ready;
    SceneObject *next;
    SceneObject *obj;
    SceneObject *piece;
    SceneTask *task;
    float *motion;
    s32 *debrisList;
    ObjTemplate *tmpl;
    s32 result;
    s32 kind;
    s32 n;
    s32 i;
    float dx, dz;
    float extent;
    float hx;
    float rad;

    obj = gTrackObjList;
    count = gSectionObjCounts[gCollSection];
    ready = 0;
    result = 0;
    for (; count != 0 && obj != NULL; obj = next) {
        next = obj->listNext;
        kind = (obj->tag >> 16) & 0xFF;
        if (kind != gCollSection) {
            continue;
        }
        count--;
        if (obj->flags & 0x01000000) {
            continue;
        }
        dz = obj->pos.z - pos->z;
        dx = obj->pos.x - pos->x;
        rad = gCollRadius + obj->model->radius;
        if (dz * dz + dx * dx >= rad * rad) {
            continue;
        }
        MtxEuler(obj->angle, gScratchMtx->m);
        if (obj->flags & gObjFlagRound) {
            gXformVertsPtr->x = pos->x - obj->pos.x + gTruckFrontSphereZ[racer->truck] * gCollRacerMtx->m[0][2];
            gXformVertsPtr->y = pos->y - obj->pos.y + gTruckFrontSphereZ[racer->truck] * gCollRacerMtx->m[1][2];
            gXformVertsPtr->z = pos->z - obj->pos.z + gTruckFrontSphereZ[racer->truck] * gCollRacerMtx->m[2][2];
            extent = gTruckFrontRadius[racer->truck];
            gCollTmp4 = gXformVertsPtr->x * gScratchMtx->m[0][0] + gXformVertsPtr->y * gScratchMtx->m[1][0] + gXformVertsPtr->z * gScratchMtx->m[2][0];
            if (!(gCollTmp4 > obj->model->max.x + extent || gCollTmp4 < obj->model->min.x - extent)) {
                gCollTmp4 = gXformVertsPtr->x * gScratchMtx->m[0][1] + gXformVertsPtr->y * gScratchMtx->m[1][1] + gXformVertsPtr->z * gScratchMtx->m[2][1];
                if (!(gCollTmp4 > obj->model->max.y + extent || gCollTmp4 < obj->model->min.y - extent)) {
                    gCollTmp4 = gXformVertsPtr->x * gScratchMtx->m[0][2] + gXformVertsPtr->y * gScratchMtx->m[1][2] + gXformVertsPtr->z * gScratchMtx->m[2][2];
                    if (gCollTmp4 <= obj->model->max.z + extent && gCollTmp4 >= obj->model->min.z - extent) {
                        goto hit;
                    }
                }
            }
            gXformVertsPtr->x = pos->x - obj->pos.x + gTruckRearSphereZ[racer->truck] * gCollRacerMtx->m[0][2];
            gXformVertsPtr->y = pos->y - obj->pos.y + gTruckRearSphereZ[racer->truck] * gCollRacerMtx->m[1][2];
            gXformVertsPtr->z = pos->z - obj->pos.z + gTruckRearSphereZ[racer->truck] * gCollRacerMtx->m[2][2];
            extent = gTruckRearRadius[racer->truck];
            gCollTmp4 = gXformVertsPtr->x * gScratchMtx->m[0][0] + gXformVertsPtr->y * gScratchMtx->m[1][0] + gXformVertsPtr->z * gScratchMtx->m[2][0];
            if (gCollTmp4 > obj->model->max.x + extent || gCollTmp4 < obj->model->min.x - extent) {
                continue;
            }
            gCollTmp4 = gXformVertsPtr->x * gScratchMtx->m[0][1] + gXformVertsPtr->y * gScratchMtx->m[1][1] + gXformVertsPtr->z * gScratchMtx->m[2][1];
            if (gCollTmp4 > obj->model->max.y + extent || gCollTmp4 < obj->model->min.y - extent) {
                continue;
            }
            gCollTmp4 = gXformVertsPtr->x * gScratchMtx->m[0][2] + gXformVertsPtr->y * gScratchMtx->m[1][2] + gXformVertsPtr->z * gScratchMtx->m[2][2];
            if (gCollTmp4 > obj->model->max.z + extent || gCollTmp4 < obj->model->min.z - extent) {
                continue;
            }
        } else {
            gXformVertsPtr[0].x = obj->model->min.x;
            gXformVertsPtr[0].y = obj->model->min.y;
            gXformVertsPtr[0].z = obj->model->min.z;
            gXformVertsPtr[1].x = obj->model->max.x;
            gXformVertsPtr[1].y = obj->model->min.y;
            gXformVertsPtr[1].z = obj->model->min.z;
            gXformVertsPtr[2].x = obj->model->max.x;
            gXformVertsPtr[2].y = obj->model->min.y;
            gXformVertsPtr[2].z = obj->model->max.z;
            gXformVertsPtr[3].x = obj->model->min.x;
            gXformVertsPtr[3].y = obj->model->min.y;
            gXformVertsPtr[3].z = obj->model->max.z;
            gXformVertsPtr[4].x = obj->model->min.x;
            gXformVertsPtr[4].y = obj->model->max.y;
            gXformVertsPtr[4].z = obj->model->min.z;
            gXformVertsPtr[5].x = obj->model->max.x;
            gXformVertsPtr[5].y = obj->model->max.y;
            gXformVertsPtr[5].z = obj->model->min.z;
            gXformVertsPtr[6].x = obj->model->max.x;
            gXformVertsPtr[6].y = obj->model->max.y;
            gXformVertsPtr[6].z = obj->model->max.z;
            gXformVertsPtr[7].x = obj->model->min.x;
            gXformVertsPtr[7].y = obj->model->max.y;
            gXformVertsPtr[7].z = obj->model->max.z;
            MtxRotateVecs(gXformVertsPtr, gScratchMtx->m[0], gSubXformVertsPtr, 8);
            hx = VecArrayMaxAbsY(gSubXformVertsPtr, 8);
            if (pos->y + gCollBounds->min.y > obj->pos.y + hx) {
                continue;
            }
            if (obj->pos.y - hx > pos->y + gCollBounds->max.y) {
                continue;
            }
            hx = VecArrayMaxAbsX(gSubXformVertsPtr, 8);
            extent = VecArrayMaxAbsZ(gSubXformVertsPtr, 8);
            if (!ready) {
                gCollPoints[0].x = gCollBounds->min.x * 1.25f * gCollYawCos + gCollBounds->max.z * 1.1f * gCollYawSin;
                gCollPoints[0].z = gCollBounds->min.x * 1.25f * -gCollYawSin + gCollBounds->max.z * 1.1f * gCollYawCos;
                gCollPoints[1].x = gCollBounds->max.x * 1.25f * gCollYawCos + gCollBounds->max.z * 1.1f * gCollYawSin;
                gCollPoints[1].z = gCollBounds->max.x * 1.25f * -gCollYawSin + gCollBounds->max.z * 1.1f * gCollYawCos;
                gCollPoints[2].x = gCollBounds->max.x * 1.25f * gCollYawCos + gCollBounds->min.z * 1.1f * gCollYawSin;
                gCollPoints[2].z = gCollBounds->max.x * 1.25f * -gCollYawSin + gCollBounds->min.z * 1.1f * gCollYawCos;
                gCollPoints[3].x = gCollBounds->min.x * 1.25f * gCollYawCos + gCollBounds->min.z * 1.1f * gCollYawSin;
                ready = 1;
                gCollPoints[3].z = gCollBounds->min.x * 1.25f * -gCollYawSin + gCollBounds->min.z * 1.1f * gCollYawCos;
            }
            gCollTmp4 = dx - gCollPoints[0].x;
            gCollTmp5 = dz - gCollPoints[0].z;
            gCollTmp6 = gCollPoints[1].x - gCollPoints[0].x;
            gCollTmp7 = gCollPoints[1].z - gCollPoints[0].z;
            gCollTmp8 = gCollPoints[3].x - gCollPoints[0].x;
            gCollTmp9 = gCollPoints[3].z - gCollPoints[0].z;
            switch ((u32)(gCollObj->angle[1] + 0x20000000) >> 30) {
            case 0:
                gCollTmp4 += hx;
                gCollTmp5 -= extent;
                gCollTmp6 += 2.0f * hx;
                gCollTmp9 -= 2.0f * extent;
                break;
            case 1:
                gCollTmp4 -= hx;
                gCollTmp5 -= extent;
                gCollTmp7 -= 2.0f * extent;
                gCollTmp8 -= 2.0f * hx;
                break;
            case 2:
                gCollTmp4 -= hx;
                gCollTmp5 += extent;
                gCollTmp6 -= 2.0f * hx;
                gCollTmp9 += 2.0f * extent;
                break;
            default:
                gCollTmp4 += hx;
                gCollTmp5 += extent;
                gCollTmp7 += 2.0f * extent;
                gCollTmp8 += 2.0f * hx;
                break;
            }
            gCollTmp14 = FloatRecipSafe(gCollTmp9 * gCollTmp6 - gCollTmp8 * gCollTmp7);
            gCollTmp15 = (gCollTmp5 * gCollTmp6 - gCollTmp4 * gCollTmp7) * gCollTmp14;
            gCollTmp14 = gCollTmp14 * (gCollTmp9 * gCollTmp4 - gCollTmp8 * gCollTmp5);
            if (gCollTmp15 < 0.0f || gCollTmp14 < 0.0f || gCollTmp15 > 1.0f || gCollTmp14 > 1.0f) {
                gCollTmp4 = dx - gCollPoints[2].x;
                gCollTmp5 = dz - gCollPoints[2].z;
                gCollTmp6 = gCollPoints[3].x - gCollPoints[2].x;
                gCollTmp7 = gCollPoints[3].z - gCollPoints[2].z;
                gCollTmp8 = gCollPoints[1].x - gCollPoints[2].x;
                gCollTmp9 = gCollPoints[1].z - gCollPoints[2].z;
                switch ((u32)(gCollObj->angle[1] + 0x20000000) >> 30) {
                case 0:
                    gCollTmp4 -= hx;
                    gCollTmp5 += extent;
                    gCollTmp6 -= 2.0f * hx;
                    gCollTmp9 += 2.0f * extent;
                    break;
                case 1:
                    gCollTmp4 += hx;
                    gCollTmp5 += extent;
                    gCollTmp7 += 2.0f * extent;
                    gCollTmp8 += 2.0f * hx;
                    break;
                case 2:
                    gCollTmp4 += hx;
                    gCollTmp5 -= extent;
                    gCollTmp6 += 2.0f * hx;
                    gCollTmp9 -= 2.0f * extent;
                    break;
                default:
                    gCollTmp4 -= hx;
                    gCollTmp5 -= extent;
                    gCollTmp7 -= 2.0f * extent;
                    gCollTmp8 -= 2.0f * hx;
                    break;
                }
                gCollTmp14 = FloatRecipSafe(gCollTmp9 * gCollTmp6 - gCollTmp8 * gCollTmp7);
                gCollTmp15 = (gCollTmp5 * gCollTmp6 - gCollTmp4 * gCollTmp7) * gCollTmp14;
                gCollTmp14 = gCollTmp14 * (gCollTmp9 * gCollTmp4 - gCollTmp8 * gCollTmp5);
                if (gCollTmp15 < 0.0f || gCollTmp14 < 0.0f || gCollTmp15 > 1.0f || gCollTmp14 > 1.0f) {
                    continue;
                }
            }
        }
    hit:
        kind = obj->kind & gLow16Mask;
        if (obj->flags & gObjFlagRound) {
            if ((racer->flags & 0x100000) && gTumbleObjAttachByKind[kind] != 0) {
                racer->wheelObj = ObjCloneAttached(obj);
                if (racer->wheelObj != NULL) {
                    racer->wheelObj->kind = 2;
                    RacerAttachWheelObj(racer, 2);
                    continue;
                }
            }
            SoundPlayAtRacer(gTumbleObjHitSounds[kind], racer, 0xFF);
            result = 0x20;
            if (racer->flags & 2) {
                piece = ObjSpawnDropAt(&gHitEffectTemplate, gCollSection, obj);
                if (piece != NULL) {
                    piece->tag = (gCollSection << 16) | 0x8000;
                    piece->pos.x = racer->pos.x + dx * 0.25f;
                    piece->pos.y = racer->pos.y;
                    piece->pos.z = racer->pos.z + dz * 0.25f;
                    task = piece->task;
                    if (task != NULL) {
                        task->vel[0] = racer->vel.x * 0.9f;
                        task->vel[1] = racer->vel.y * 0.9f;
                        task->vel[2] = racer->vel.z * 0.9f;
                    }
                }
            }
            if (obj->flags & 0x400000) {
                if (obj->flags & gObjFlagHasAnim) {
                    AnimStop(obj);
                    obj->flags &= ~gObjFlagHasAnim;
                }
                if ((obj->flags & gObjFlagHasTask) && (task = obj->task) != NULL) {
                    TaskRestartRaw((OffroadSchedulerItem *)task, ObjTumbleTask);
                    task->classMask = 0x2800;
                } else {
                    task = TaskCreateRaw(ObjTumbleTask, 0x2800);
                    RumbleRacerShort(racer);
                }
                if (task != NULL) {
                    obj->task = task;
                    obj->flags |= gObjFlagHasTask;
                    task->obj = obj;
                    motion = task->vel; /* motion[3..5]: spin */
                    gCollTmp5 = AngleSinCos(racer->heading, &gCollTmp4);
                    gCollTmp14 = RandSigned() * 0.5f;
                    if (gCollTmp14 < 0.0f) {
                        gCollTmp14 -= 0.5f;
                    } else {
                        gCollTmp14 += 0.5f;
                    }
                    gCollTmp14 = gCollTmp14 * 31.288889f;
                    gCollTmp15 = racer->params->bumpWeight * 0.5f;
                    motion[0] = racer->vel.x * gCollTmp15 + gCollTmp5 * 15.644444f + gCollTmp14 * gCollTmp4;
                    motion[1] = racer->speed * 0.1f + 22.0f;
                    motion[2] = racer->vel.z * gCollTmp15 + gCollTmp4 * 15.644444f + gCollTmp14 * gCollTmp5;
                    if (kind == 1 && gPathObjKnocked == 0) {
                        gThrowVelPtr->x = racer->vel.x * 0.5f + gCollTmp5 * 15.644444f;
                        gThrowVelPtr->y = motion[1];
                        gThrowVelPtr->z = racer->vel.z * 0.5f + gCollTmp4 * 15.644444f;
                        gPathObjKnocked = kind;
                    }
                    motion[3] = RandSigned() * 47721860.0f;
                    motion[5] = 0.0f;
                    gCollTmp6 = obj->pos.y - pos->y;
                    motion[4] = 2.0f * ObjKnockSpinRate(motion, dx, gCollTmp6, dz, obj->model->radius);
                    task->sound = gTumbleObjLandSounds[kind];
                    task->volume = 0xFF;
                    obj->pos.x += gFrameTicks * motion[0];
                    obj->pos.y += gFrameTicks * motion[1];
                    obj->pos.z += gFrameTicks * motion[2];
                    RumbleRacerShort(racer);
                }
            } else {
                RacerHitObjStub(obj, racer);
            }
            if (racer->speed > 125.155556f) {
                gCollTmp15 = racer->params->bumpWeight - 1.0f;
                gCollTmp14 = gCollTmp15 * 0.15f + 0.5f;
                gCollVelDelta.x = gCollTmp14 * racer->vel.x;
                gCollVelDelta.z = gCollTmp14 * racer->vel.z;
                gCollTmp14 = (racer->angle[1] - obj->angle[1]) * 8.381903e-08f;
                gCollTmp14 = (gCollTmp14 < 0.0f) ? -gCollTmp14 : gCollTmp14;
                if (!(obj->flags & 0x400000) || (racer->helmetValue == 0 && !(gCollTmp14 < 25.0f))) {
                    gCollTmp14 = 0.03f - gCollTmp15 * 0.015f;
                    racer->vel.y = gCollTmp14 * racer->speed + 24.750002f;
                    kind = racer->speed * 0.009131356f;
                    if (kind > 2) {
                        kind = 2;
                    } else if (kind <= 0) {
                        kind = 1;
                    }
                    RacerStartFlip(racer, -kind, 2);
                }
            } else {
                kind = AngleAtan2Lerp(dx, dz);
                if (racer->helmetValue != 0) {
                    gCollTmp14 = 0.15f;
                } else {
                    gCollTmp14 = 0.0f;
                }
                gCollTmp14 -= (racer->params->bumpWeight - 1.0f) * 0.15f;
                gCollVelDelta.y = -(gCollTmp14 * racer->speed + 31.288889f);
                gCollVelDelta.x = gCollVelDelta.y * AngleSinCosLerp(kind, &gCollVelDelta.z);
                gCollVelDelta.z *= gCollVelDelta.y;
            }
            gCollVelDelta.x -= racer->vel.x;
            gCollVelDelta.z -= racer->vel.z;
            racer->vel.x += gCollVelDelta.x;
            racer->vel.z += gCollVelDelta.z;
            racer->accel.x = gCollVelDelta.x;
            racer->accel.z = gCollVelDelta.z;
            if (!(obj->flags & 0x400000)) {
                gCollTmp14 = racer->vel.x * racer->vel.x + racer->vel.z * racer->vel.z;
                if (gCollTmp14 < 978.99457f) {
                    RacerStartRecovery(racer, 30);
                }
            }
        } else if (obj->flags & 0x400000) {
            if (kind == 11 && (obj->flags & gObjFlagActive)) {
                SoundPlay(0x93);
            } else {
                SoundPlayAtRacer(gBreakObjHitSounds[kind], racer, 0xFF);
            }
            debrisList = gObjBreakDebris[kind];
            n = *debrisList++;
            for (i = 0; i < n; i++) {
                tmpl = (ObjTemplate *)*debrisList++;
                piece = ObjSpawnDropAt(tmpl, gCollSection, obj);
                if (piece == NULL) {
                    continue;
                }
                if (tmpl == &gFxPuffTemplate) {
                    piece->alpha = 0x60002090;
                }
                piece->pos.y += 96.0f;
                if (racer->flags & 0x100000) {
                    piece->pos.y += 48.0f;
                }
                if (kind == 21) {
                    piece->paletteBase += 0x20;
                }
                if (kind == 30) {
                    piece->paletteBase += 0x20;
                }
                task = piece->task;
                if (task == NULL) {
                    continue;
                }
                task->vel[0] = racer->vel.x;
                task->vel[1] = 7.822222f;
                task->vel[2] = racer->vel.z;
                if (i != 0) {
                    task->vel[0] += 2.0f * RandSignedA() * 7.822222f;
                    task->vel[1] += RandSignedA() * 7.822222f;
                    task->vel[2] += 2.0f * RandSignedA() * 7.822222f;
                }
                piece->pos.x += gFrameTicks * 1.5f * task->vel[0];
                piece->pos.y += gFrameTicks * task->vel[1];
                piece->pos.z += gFrameTicks * 1.5f * task->vel[2];
            }
            for (i = *debrisList++, n = *debrisList++; i != 0; i--) {
                piece = ObjAlloc((u32 *)*debrisList++); /* the list holds template addresses */
                if (piece == NULL) {
                    continue;
                }
                piece->pos = obj->pos;
                *(Rot *)piece->angle = *(Rot *)obj->angle; /* one struct copy, as retail */
                piece->slot = obj->slot;
                piece->progress = obj->progress;
                piece->tag = obj->tag;
                piece->paletteTable = gObjSheetPaletteTables[n];
                piece->paletteBase = gObjSheetPaletteBases[n];
                piece->imageBase = gObjSheetImageBases[n];
                if (kind == 21) {
                    piece->paletteBase += 0x20;
                }
                piece->flags |= 0x01001000;
                ObjAdd(piece);
                gSectionObjCounts[gCollSection]++;
                task = TaskCreateRaw(ObjBounce75Task, 0x2800);
                RumbleRacerShort(racer);
                if (task == NULL) {
                    continue;
                }
                piece->task = task;
                piece->flags |= gObjFlagHasTask;
                task->obj = piece;
                motion = task->vel; /* motion[3..5]: spin */
                gCollTmp5 = AngleSinCos(racer->heading, &gCollTmp4);
                gCollTmp14 = RandSigned();
                if (gCollTmp14 < 0.0f) {
                    gCollTmp14 = (gCollTmp14 * gCollTmp14 - 1.5f) * 7.822222f;
                } else {
                    gCollTmp14 = (1.5f - gCollTmp14 * gCollTmp14) * 7.822222f;
                }
                motion[0] = racer->vel.x + gCollTmp5 * 15.644444f + gCollTmp14 * gCollTmp4;
                motion[1] = 33.0f;
                if (racer->vel.y > 0.0f) {
                    motion[1] = racer->vel.y + 33.0f;
                }
                motion[2] = racer->vel.z + gCollTmp4 * 15.644444f + gCollTmp14 * gCollTmp5;
                motion[3] = RandSigned() * 59652324.0f;
                motion[4] = RandSigned() * 59652324.0f;
                motion[5] = RandSigned() * 59652324.0f;
                if (i == 1) {
                    task->sound = gBreakDebrisLandSounds[kind];
                    task->volume = 0xFF;
                } else {
                    task->sound = 0;
                    task->volume = 0;
                }
                piece->pos.x += gFrameTicks * motion[0];
                piece->pos.y += gFrameTicks * motion[1];
                piece->pos.z += gFrameTicks * motion[2];
            }
            gCollTmp14 = gBreakObjDragByKind[kind] * (2.25f - racer->params->bumpWeight);
            result = 0x10;
            if (racer->helmetValue != 0) {
                gCollTmp14 *= 0.5f;
            }
            gCollVelDelta.x = racer->vel.x * gCollTmp14;
            gCollVelDelta.y = racer->vel.y * gCollTmp14;
            gCollVelDelta.z = racer->vel.z * gCollTmp14;
            racer->vel.x += gCollVelDelta.x;
            racer->vel.y += gCollVelDelta.y;
            racer->vel.z += gCollVelDelta.z;
            racer->accel.x = gCollVelDelta.x;
            racer->accel.y = gCollVelDelta.y;
            racer->accel.z = gCollVelDelta.z;
            ObjFree(obj);
        } else {
            if (racer->flags & 2) {
                if (obj->flags & 0x800000) {
                    piece = ObjSpawnDropAt(&gHitEffectTemplate, gCollSection, obj);
                    if (piece != NULL) {
                        piece->tag = (gCollSection << 16) | 0x8000;
                        task = piece->task;
                        if (task != NULL) {
                            task->vel[0] = racer->vel.x * 0.9f;
                            task->vel[1] = racer->vel.y * 0.9f;
                            task->vel[2] = racer->vel.z * 0.9f;
                        }
                    }
                }
                SoundPlayScaledForPlayer(gBounceObjHitSounds[kind], 0xFF, 1.0f, RacerPlayerIndex(racer));
            }
            if ((obj->flags & gObjFlagHasTask) && (task = obj->task) != NULL) {
                TaskRestartRaw((OffroadSchedulerItem *)task, ObjBounce50Task);
                task->classMask = 0x2800;
            } else {
                task = TaskCreateRaw(ObjBounce50Task, 0x2800);
            }
            if (task != NULL) {
                obj->task = task;
                obj->flags |= gObjFlagHasTask;
                task->obj = obj;
                motion = task->vel; /* motion[3..5]: spin */
                gCollTmp5 = AngleSinCos(racer->heading, &gCollTmp4);
                motion[0] = racer->vel.x + gCollTmp5 * 7.822222f;
                motion[1] = racer->speed * 0.25f + 11.0f;
                if (motion[1] > 66.0f) {
                    motion[1] = 66.0f;
                }
                motion[2] = racer->vel.z + gCollTmp4 * 7.822222f;
                if (obj->flags & 0x800000) {
                    motion[0] *= 0.6f;
                    motion[1] *= 0.6f;
                    motion[2] *= 0.6f;
                    if ((gCollTmp14 = RandSigned()) < 0.0f) {
                        gCollTmp14 -= 0.5f;
                    } else {
                        gCollTmp14 += 0.5f;
                    }
                    gCollTmp14 = gCollTmp14 * 31.288889f;
                } else {
                    gCollTmp14 = RandSigned() * 7.822222f;
                }
                motion[0] += gCollTmp14 * gCollTmp4;
                motion[2] += gCollTmp14 * gCollTmp5;
                motion[3] = RandSigned() * 35791396.0f;
                motion[5] = RandSigned() * 35791396.0f;
                gCollTmp6 = (obj->pos.y - pos->y) * 0.25f;
                motion[4] = ObjKnockSpinRate(motion, dx * 0.25f, gCollTmp6, dz * 0.25f, obj->model->radius);
                task->sound = gBounceObjLandSounds[kind];
                task->volume = 0xFF;
                obj->pos.x += gFrameTicks * motion[0];
                obj->pos.y += gFrameTicks * motion[1];
                obj->pos.z += gFrameTicks * motion[2];
            }
            gCollTmp14 = gBounceObjDragByKind[kind] * (2.25f - racer->params->bumpWeight);
            result = 0x10;
            if (racer->helmetValue != 0) {
                gCollTmp14 *= 0.5f;
            }
            gCollVelDelta.x = racer->vel.x * gCollTmp14;
            gCollVelDelta.y = racer->vel.y * gCollTmp14;
            gCollVelDelta.z = racer->vel.z * gCollTmp14;
            racer->vel.x += gCollVelDelta.x;
            racer->vel.y += gCollVelDelta.y;
            racer->vel.z += gCollVelDelta.z;
            racer->accel.x = gCollVelDelta.x;
            racer->accel.y = gCollVelDelta.y;
            racer->accel.z = gCollVelDelta.z;
        }
    }
    return result;
}

/* Keeps the body's left or right corners (by roll, else by racer->roadPos) out of
   the ground: for the corner over each of two wheel cells flagged 2, the
   car-type matrix rotates the bounds corner (gCollBounds) to a world point;
   if CollSectionItemsHeight finds ground above it, the racer is pushed up, its
   vertical speed is bounced and damped and 0x40 is returned. */
s32 RacerCollideCeiling(Racer *racer, RacerVec3 *pos)
{
    float (*mtx)[4];
    s32 side;
    s32 cell;
    s32 unk;
    float height;

    unk = 0;
    if (racer->groundedWheels != 0) {
        return 0;
    }
    mtx = gRacerMatrices[racer->index].m;
    if (racer->angle[2] < -59652324.0f) {
        side = 0;
    } else if (racer->angle[2] > 59652324.0f) {
        side = 1;
    } else if (racer->roadPos >= 0.5f) {
        side = 0;
    } else {
        side = 1;
    }
    cell = racer->wheel[side].cell;
    if (gTrackSections[cell].flags & 2) {
        if (side) {
            gCollPoints[0].x = gCollBounds->min.x * mtx[0][0] + gCollBounds->max.y * mtx[0][1] + gCollBounds->max.z * mtx[0][2] + pos->x;
            gCollPoints[0].y = gCollBounds->min.x * mtx[1][0] + gCollBounds->max.y * mtx[1][1] + gCollBounds->max.z * mtx[1][2] + pos->y;
            gCollPoints[0].z = gCollBounds->min.x * mtx[2][0] + gCollBounds->max.y * mtx[2][1] + gCollBounds->max.z * mtx[2][2] + pos->z;
        } else {
            gCollPoints[0].x = gCollBounds->max.x * mtx[0][0] + gCollBounds->max.y * mtx[0][1] + gCollBounds->max.z * mtx[0][2] + pos->x;
            gCollPoints[0].y = gCollBounds->max.x * mtx[1][0] + gCollBounds->max.y * mtx[1][1] + gCollBounds->max.z * mtx[1][2] + pos->y;
            gCollPoints[0].z = gCollBounds->max.x * mtx[2][0] + gCollBounds->max.y * mtx[2][1] + gCollBounds->max.z * mtx[2][2] + pos->z;
        }
        height = CollSectionItemsHeight(gCollPoints[0].x, gCollPoints[0].z, &cell, &gCollPoints[1].x, &unk);
        if (height != 1.1754942e-38f) {
            height -= gCollPoints[0].y;
            if (height < 0.0f) {
                SoundPlayAtRacer(0x2EE, racer, 0xFF);
                racer->pos.y += gPhysicsStep * racer->vel.y + height;
                pos->y += height;
                if (racer->vel.y > 0.0f) {
                    racer->vel.y *= -0.25f;
                }
                gCollTmp14 = 0.6f;
                if (racer->helmetValue != 0) {
                    gCollTmp14 = 0.70000005f;
                }
                racer->vel.y -= 33.0f;
                racer->vel.x *= gCollTmp14;
                racer->vel.z *= gCollTmp14;
                if (racer->flags & 0x20) {
                    RacerStartFlip(racer, 1, 0);
                } else if (racer->angVel.x > -0.05235988f) {
                    racer->angVel.x = -0.05235988f;
                }
                return 0x40;
            }
        }
    }
    cell = racer->wheel[side + 2].cell;
    if (gTrackSections[cell].flags & 2) {
        if (side) {
            gCollPoints[0].x = gCollBounds->min.x * mtx[0][0] + gCollBounds->max.y * mtx[0][1] + gCollBounds->min.z * mtx[0][2] + pos->x;
            gCollPoints[0].y = gCollBounds->min.x * mtx[1][0] + gCollBounds->max.y * mtx[1][1] + gCollBounds->min.z * mtx[1][2] + pos->y;
            gCollPoints[0].z = gCollBounds->min.x * mtx[2][0] + gCollBounds->max.y * mtx[2][1] + gCollBounds->min.z * mtx[2][2] + pos->z;
        } else {
            gCollPoints[0].x = gCollBounds->max.x * mtx[0][0] + gCollBounds->max.y * mtx[0][1] + gCollBounds->min.z * mtx[0][2] + pos->x;
            gCollPoints[0].y = gCollBounds->max.x * mtx[1][0] + gCollBounds->max.y * mtx[1][1] + gCollBounds->min.z * mtx[1][2] + pos->y;
            gCollPoints[0].z = gCollBounds->max.x * mtx[2][0] + gCollBounds->max.y * mtx[2][1] + gCollBounds->min.z * mtx[2][2] + pos->z;
        }
        height = CollSectionItemsHeight(gCollPoints[0].x, gCollPoints[0].z, &cell, &gCollPoints[1].x, &unk);
        if (height != 1.1754942e-38f) {
            height -= gCollPoints[0].y;
            if (height < 0.0f) {
                SoundPlayAtRacer(0x2EE, racer, 0xFF);
                racer->pos.y += gPhysicsStep * racer->vel.y + height;
                pos->y += height;
                if (racer->vel.y > 0.0f) {
                    racer->vel.y *= -0.25f;
                }
                gCollTmp14 = 0.6f;
                if (racer->helmetValue != 0) {
                    gCollTmp14 = 0.70000005f;
                }
                racer->vel.y -= 33.0f;
                racer->vel.x *= gCollTmp14;
                racer->vel.z *= gCollTmp14;
                if (racer->flags & 0x20) {
                    RacerStartFlip(racer, 1, 0);
                } else if (racer->angVel.x > -0.05235988f) {
                    racer->angVel.x = -0.05235988f;
                }
                return 0x40;
            }
        }
    }
    return 0;
}

/* Pickup collection: for each pickup in the racer's section (within one of
   gCollSection) and near the racer, tests the pickup position against the
   car's footprint, built once per call as two triangles of the rotated
   bounds corners (scaled up for flag 2), using barycentric coordinates.
   A hit gives the pickup to the racer and frees it; pickups behind the last
   racer's section are freed (OBJ_SECTION, the tag's section byte). */
void RacerCollectPickups(Racer *racer)
{
    SceneObject *pickup;
    SceneObject *next;
    s32 ready;
    s32 sectionGap;
    float dx;
    float dz;
    float sx;
    float sz;

    if (racer->flags & 0x20) {
        return;
    }
    pickup = gPickupListHead;
    ready = 0;
    for (; pickup != 0; pickup = next) {
        next = pickup->listNext;
        if (OBJ_SECTION(pickup) >= gRacersByPlace[gNumRacers - 1]->section - 1) {
            sectionGap = OBJ_SECTION(pickup);
            sectionGap -= gCollSection;
            if (sectionGap < 0) {
                sectionGap = gCollSection - OBJ_SECTION(pickup);
            }
            if (sectionGap < 2) {
                dz = pickup->pos.z - racer->pos.z;
                dx = pickup->pos.x - racer->pos.x;
                if (!(dz * dz + dx * dx >= gCollRadiusSq)) {
                    if (!ready) {
                        ready = 1;
                        sx = 1.75f;
                        sz = 1.4f;
                        if (racer->flags & 2) {
                            sx = 2.0125f;
                            sz = 1.6099999f;
                        }
                        gCollPoints[0].x = sx * gCollBounds->min.x * gCollYawCos + sz * gCollBounds->max.z * gCollYawSin;
                        gCollPoints[0].z = sx * gCollBounds->min.x * -gCollYawSin + sz * gCollBounds->max.z * gCollYawCos;
                        gCollPoints[1].x = sx * gCollBounds->max.x * gCollYawCos + sz * gCollBounds->max.z * gCollYawSin;
                        gCollPoints[1].z = sx * gCollBounds->max.x * -gCollYawSin + sz * gCollBounds->max.z * gCollYawCos;
                        gCollPoints[2].x = sx * gCollBounds->max.x * gCollYawCos + sz * gCollBounds->min.z * gCollYawSin;
                        gCollPoints[2].z = sx * gCollBounds->max.x * -gCollYawSin + sz * gCollBounds->min.z * gCollYawCos;
                        gCollPoints[3].x = sx * gCollBounds->min.x * gCollYawCos + sz * gCollBounds->min.z * gCollYawSin;
                        gCollPoints[3].z = sx * gCollBounds->min.x * -gCollYawSin + sz * gCollBounds->min.z * gCollYawCos;
                        gCollTmp6 = gCollPoints[1].x - gCollPoints[0].x;
                        gCollTmp7 = gCollPoints[1].z - gCollPoints[0].z;
                        gCollTmp8 = gCollPoints[3].x - gCollPoints[0].x;
                        gCollTmp9 = gCollPoints[3].z - gCollPoints[0].z;
                        if (gCollTmp6 != 0.0f) {
                            gCollTmp17 = FloatRecipSafe(gCollTmp9 * gCollTmp6 - gCollTmp8 * gCollTmp7);
                        } else {
                            gCollTmp17 = FloatRecipSafe(gCollTmp8);
                        }
                        if (gCollTmp8 == 0.0f) {
                            gCollTmp16 = FloatRecipSafe(gCollTmp6);
                        } else {
                            gCollTmp16 = FloatRecipSafe(gCollTmp9 * gCollTmp6 - gCollTmp8 * gCollTmp7);
                        }
                        gCollTmp10 = gCollPoints[3].x - gCollPoints[2].x;
                        gCollTmp11 = gCollPoints[3].z - gCollPoints[2].z;
                        gCollTmp12 = gCollPoints[1].x - gCollPoints[2].x;
                        gCollTmp13 = gCollPoints[1].z - gCollPoints[2].z;
                        if (gCollTmp10 != 0.0f) {
                            gCollTmp19 = FloatRecipSafe(gCollTmp13 * gCollTmp10 - gCollTmp12 * gCollTmp11);
                        } else {
                            gCollTmp19 = FloatRecipSafe(gCollTmp12);
                        }
                        if (gCollTmp12 == 0.0f) {
                            gCollTmp18 = FloatRecipSafe(gCollTmp10);
                        } else {
                            gCollTmp18 = FloatRecipSafe(gCollTmp13 * gCollTmp10 - gCollTmp12 * gCollTmp11);
                        }
                    }
                    gCollTmp4 = dx - gCollPoints[0].x;
                    gCollTmp5 = dz - gCollPoints[0].z;
                    if (gCollTmp6 == 0.0f) {
                        gCollTmp15 = gCollTmp4 * gCollTmp17;
                    } else {
                        gCollTmp15 = (gCollTmp5 * gCollTmp6 - gCollTmp4 * gCollTmp7) * gCollTmp17;
                    }
                    if (gCollTmp8 == 0.0f) {
                        gCollTmp14 = gCollTmp4 * gCollTmp16;
                    } else {
                        gCollTmp14 = (gCollTmp9 * gCollTmp4 - gCollTmp8 * gCollTmp5) * gCollTmp16;
                    }
                    if (gCollTmp15 < 0.0f || gCollTmp14 < 0.0f || gCollTmp15 > 1.0f || gCollTmp14 > 1.0f) {
                        gCollTmp4 = dx - gCollPoints[2].x;
                        gCollTmp5 = dz - gCollPoints[2].z;
                        if (gCollTmp10 == 0.0f) {
                            gCollTmp15 = gCollTmp4 * gCollTmp19;
                        } else {
                            gCollTmp15 = (gCollTmp5 * gCollTmp10 - gCollTmp4 * gCollTmp11) * gCollTmp19;
                        }
                        if (gCollTmp12 == 0.0f) {
                            gCollTmp14 = gCollTmp4 * gCollTmp18;
                        } else {
                            gCollTmp14 = (gCollTmp13 * gCollTmp4 - gCollTmp12 * gCollTmp5) * gCollTmp18;
                        }
                        if (gCollTmp15 < 0.0f || gCollTmp14 < 0.0f || gCollTmp15 > 1.0f || gCollTmp14 > 1.0f) {
                            continue;
                        }
                    }
                    RewardGive(racer, pickup->kind & gLow16Mask, 1);
                    ObjFree(pickup);
                }
            }
        } else {
            ObjFree(pickup);
        }
    }
}

#define CONSTANT_HAZARD(value) ((void)0)

#define HAZARD_ONE() 1.0f

#define STEP_AXIS(axis) \
    if (entity->vel.axis < 0.0f ? HAZARD_ONE() < -entity->vel.axis : \
        entity->vel.axis > 1.0f) \
        output->axis = entity->pos.axis + gPhysicsStep * entity->vel.axis; \
    else output->axis = entity->pos.axis

/* Axis-wise dead zone, not a vector-length threshold. */
void RacerStepPosition(Racer *entity, RacerVec3 *output) {
    STEP_AXIS(x);
    STEP_AXIS(y);
    STEP_AXIS(z);
}

/* Publish the entity's stage, descriptor, bounds and record globals, damp a
   flagged entity, then run the six collision passes on a proposed move and
   commit it unless one of them reports a hit. */
int RacerMoveCollide(Racer *entity) {
    RacerVec3 *proposed;
    int result;

    gCollSection = entity->section;
    gCollSectionProps = gTrackSections[gCollSection].data->groupCount;
    gCollObj = (SceneObject *)entity->body; /* the racer body's object head */
    gCollBounds = gCollObj->model;
    gCollRacerMtx = &gRacerMatrices[entity->index];
    gCollRadius = gCollBounds->radius;
    gCollRadiusSq = gCollRadius * gCollRadius;
    gCollYawSin = AngleSinCosLerp(gCollObj->angle[1], &gCollYawCos);
    if (entity->flags & 0x04000000) {
        entity->vel.x *= 0.95f;
        entity->vel.z *= 0.95f;
        if (entity->vel.y > 0.0f) entity->vel.y *= 0.95f;
    }
    proposed = &gCollProposedPos;
    RacerStepPosition(entity, proposed);
    result = RacerCollideEdge(entity, proposed);
    result |= RacerCollideCeiling(entity, proposed);
    result |= RacerCollideRacers(entity, proposed);
    result |= RacerCollideProps(entity, proposed);
    result |= RacerCollideLooseProps(entity, proposed);
    result |= RacerCollideObjects(entity, proposed);
    if (result) RacerStepPosition(entity, &entity->pos);
    else entity->pos = *proposed;
    RacerCollectPickups(entity);
    return result;
}

/* Twin of 80010C1C that runs only the first two collision passes. */
int RacerMoveCollideTrack(Racer *entity) {
    RacerVec3 *proposed;
    int result;

    gCollSection = entity->section;
    gCollSectionProps = gTrackSections[gCollSection].data->groupCount;
    gCollObj = (SceneObject *)entity->body; /* the racer body's object head */
    gCollBounds = gCollObj->model;
    gCollRacerMtx = &gRacerMatrices[entity->index];
    gCollRadius = gCollBounds->radius;
    gCollRadiusSq = gCollRadius * gCollRadius;
    gCollYawSin = AngleSinCosLerp(gCollObj->angle[1], &gCollYawCos);
    if (entity->flags & 0x04000000) {
        entity->vel.x *= 0.95f;
        entity->vel.z *= 0.95f;
        if (entity->vel.y > 0.0f) entity->vel.y *= 0.95f;
    }
    proposed = &gCollProposedPos;
    RacerStepPosition(entity, proposed);
    result = RacerCollideEdge(entity, proposed);
    result |= RacerCollideCeiling(entity, proposed);
    if (result) RacerStepPosition(entity, &entity->pos);
    else entity->pos = *proposed;
    RacerCollectPickups(entity);
    return result;
}
