/* kmc-flags: -g */
#include "offroad_sound.h"

typedef struct {
    float x, y, z;
} Vec3f;

typedef struct Obj Obj;
struct Obj {
    u8 pad0[0x8];
    s32 unk8;
    u8 padC[0x8];
    u32 flags;
    s32 unk18;
    s32 unk1C;
    s32 unk20;
    u8 pad24[0xC];
    Vec3f pos;
    s32 rotX;
    s32 rotY;
    s32 rotZ;
    s32 unk48;
    s32 unk4C;
    s32 unk50;
    u8 pad54[0x4];
    struct Debris *debris;
}; /* 0x5C bytes */

typedef struct Debris Debris;
struct Debris {
    u8 pad0[0x14];
    Obj *obj;
    Vec3f vel;
    float unk24;
    float unk28;
    float unk2C;
    s32 unk30;
    s32 unk34;
}; /* 0x38 bytes */

typedef struct Ctx Ctx;
struct Ctx {
    u8 pad0[0x4];
    u32 callback;
    u8 pad8[0xC];
    Obj *obj;
    float speed;
    float angle;
    s32 bounces;
    s32 unk24;
    s32 sound;
}; /* 0x2C bytes */

extern Ctx *gCurrentTask; /* current scheduler context */
extern s32 gFrameTicks;
extern float *gScratchMtx; /* 3x4 matrix */
extern Vec3f *gXformVertsPtr;
extern s32 gToppleDebris[], gToppleDebris2[];
extern s32 gObjSheetData[2], gObjSheetTexels[2], gObjSheetPalettes[2];
extern s32 *gSectionObjCounts;
extern u32 gObjFlagHasTask, gObjFlagActive;
extern void MtxEuler(s32 *, float *);
extern Obj *ObjAlloc(s32);
extern void ObjAdd(Obj *);
extern Debris *TaskCreateRaw(void (*)(void), u32);
extern float AngleSinCos(s32, float *);
extern float RandSigned(void);
extern Obj *ObjCloneCurrent(s32, s32);
extern void ObjDebrisTask(void), ObjFreeWhenAllPassed(void);
extern void TaskSetNext(u32 callback, s32 delay);

/* Falling/bouncing object task: integrates the context's fall speed into a
   binary-angle tilt (rotX). On each impact (angle below -60 degrees) it
   computes the impact point from the object's matrix, spawns the debris
   objects listed in gToppleDebris ({model, heading} pairs, 0-terminated)
   with ObjDebrisTask motion tasks, kicks the already-spawned pieces in
   gToppleDebris2, and bounces back with -0.15x speed until the bounce count
   runs out, then hands over to ObjFreeWhenAllPassed. */
void ObjToppleStep(void)
{
    s32 i;
    s32 *p;
    s32 model;
    s32 angle;
    Obj *o;
    Debris *d;
    float *m;

    for (i = 0; i < gFrameTicks; i++) {
        if ((gCurrentTask->speed -= 596523.25f) < -71582792.0f) gCurrentTask->speed = -71582792.0f;
        if ((gCurrentTask->angle += gCurrentTask->speed) < -715827904.0f) {
            gCurrentTask->angle = -715827904.0f;
            gCurrentTask->obj->rotX = 0xD5555540;
            MtxEuler(&gCurrentTask->obj->rotX, gScratchMtx);
            m = gScratchMtx;
            gXformVertsPtr->x = m[0] * 0.0f + m[1] * 3840.0f + m[2] * 1280.0f + gCurrentTask->obj->pos.x;
            gXformVertsPtr->y = m[4] * 0.0f + m[5] * 3840.0f + m[6] * 1280.0f + gCurrentTask->obj->pos.y;
            gXformVertsPtr->z = m[8] * 0.0f + m[9] * 3840.0f + m[10] * 1280.0f + gCurrentTask->obj->pos.z;
            p = gToppleDebris;
            while ((model = *p++) != 0) {
                angle = gCurrentTask->obj->rotY - 0x80000000 + *p++;
                o = ObjAlloc(model);
                if (o == 0) {
                    continue;
                }
                o->pos = *gXformVertsPtr;
                o->rotX = 0;
                o->rotY = 0;
                o->rotZ = 0;
                o->unk8 = gCurrentTask->obj->unk8;
                o->unk20 = gCurrentTask->obj->unk20;
                o->unk18 = gCurrentTask->obj->unk18;
                o->unk1C = 7;
                o->unk48 = gObjSheetData[1];
                o->unk4C = gObjSheetTexels[1];
                o->unk50 = gObjSheetPalettes[1];
                o->flags |= 0x10801000;
                ObjAdd(o);
                gSectionObjCounts[gCurrentTask->unk24]++;
                d = TaskCreateRaw(ObjDebrisTask, 0x2800);
                if (d == 0) {
                    continue;
                }
                o->flags |= gObjFlagHasTask;
                o->debris = d;
                d->obj = o;
                d->vel.x = AngleSinCos(angle, &d->vel.z) * 39.111111f;
                d->vel.z *= 39.111111f;
                d->vel.y = -31.288889f;
                d->unk24 = RandSigned() * 59652324.0f;
                d->unk28 = RandSigned() * 59652324.0f;
                d->unk2C = RandSigned() * 59652324.0f;
                d->unk30 = 417;
                d->unk34 = 255;
                o->pos.x += gFrameTicks * d->vel.x;
                o->pos.y += gFrameTicks * d->vel.y;
                o->pos.z += gFrameTicks * d->vel.z;
            }
            p = gToppleDebris2;
            while ((model = *p++) != 0) {
                angle = gCurrentTask->obj->rotY - 0x80000000 + *p++;
                o = ObjCloneCurrent(model, gCurrentTask->unk24);
                if (o == 0) {
                    continue;
                }
                o->pos = *gXformVertsPtr;
                o->unk4C += 32;
                d = o->debris;
                if (d == 0) {
                    continue;
                }
                d->vel.x = AngleSinCos(angle, &d->vel.z) * 62.577778f;
                d->vel.z *= 62.577778f;
                o->pos.x += gFrameTicks * d->vel.x;
                o->pos.z += gFrameTicks * d->vel.z;
            }
            if (--gCurrentTask->bounces > 0) {
                gCurrentTask->speed *= -0.15f;
            } else {
                TaskSetNext((u32)ObjFreeWhenAllPassed, 0);
                return;
            }
        } else {
            gCurrentTask->obj->rotX = gCurrentTask->angle;
        }
    }
    if (gCurrentTask->sound == 0 && gCurrentTask->angle < -477218592.0f && (gCurrentTask->obj->flags & gObjFlagActive)) {
        gCurrentTask->sound = SoundPlayScaled(228, 255, 1.0f);
    }
    TaskSetNext(gCurrentTask->callback, 1);
}
