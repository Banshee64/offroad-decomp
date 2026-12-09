/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    float x, y, z;
} Vec3f;

typedef struct {
    float x, y, z;
    float dist; /* cumulative distance along the path */
} PathNode; /* 16 bytes */

typedef struct {
    u8 pad0[8];
    s32 unk8;
} Thing;

typedef struct Obj Obj;
struct Obj {
    u8 pad0[0x8];
    s32 unk8;
    u8 padC[0xC];
    u32 unk18;
    u8 pad1C[0x4];
    s32 unk20;
    u8 pad24[0xC];
    Vec3f pos;
    s32 rotX;
    s32 rotY;
    s32 rotZ;
}; /* 0x48 bytes */

typedef struct Ctx Ctx;
struct Ctx {
    u8 pad0[0x4];
    u32 callback;
    u8 pad8[0xC];
    Obj *obj;
    u8 pad18[0x4];
    s32 unk1C;
    u8 pad20[0x8];
    Thing *unk28;
    float speed;
    s32 unk30;
    s32 unk34;
    s32 count;
    PathNode *path;
    s32 idx;
}; /* 0x44 bytes */

extern Ctx *gCurrentTask; /* current scheduler context */
extern s32 gFrameTicks;
extern float *gScratchMtx; /* 3x4 matrix */
extern Vec3f *gXformVertsPtr;
extern s32 *gSectionObjCounts;
extern s32 gObjGroundNormalPtr, gCollHitCellIndex;
extern float FloatRecipSafe(float);
extern s32 AngleAtan2Lerp(float, float);
extern s32 AngleAsinLerp(float);
extern void MtxEuler(s32 *, float *);
extern float CollGroundHeight(float, float, s32 *, s32, Thing **, s32 *);
extern s32 ObjFindTaggedInList(Thing *, s32, s32, s32);
extern s32 CameraProgressDelta(s32);
extern void TaskCreate(void (*)(void), u32);
extern void ObjFlyPathExit(void), ObjFlySoundTask(void);
extern void TaskSetNext(u32 callback, s32 delay);

/* Path-driving object task: projects the object onto the current segment
   of its 16-byte node path (FloatRecipSafe = reciprocal), advances past
   nodes it has overrun, aims the object along the segment, banks it
   (rotZ, clamped to +-40 degrees) toward the average heading change of the
   next nodes, moves it by speed * frame count along its forward vector,
   then updates its ground cell and starts ObjFlySoundTask once when near.
   Hands over to ObjFlyPathExit at the end of the path. */
void ObjFlyPathStep(void)
{
    PathNode *path;
    float a;
    float d;
    float s;
    s32 i;

    if (gCurrentTask->idx >= gCurrentTask->count - 1) {
        TaskSetNext((u32)ObjFlyPathExit, 0);
        return;
    }
    path = gCurrentTask->path;
    gXformVertsPtr[0].x = path[gCurrentTask->idx + 1].x - path[gCurrentTask->idx].x;
    gXformVertsPtr[0].y = path[gCurrentTask->idx + 1].y - path[gCurrentTask->idx].y;
    gXformVertsPtr[0].z = path[gCurrentTask->idx + 1].z - path[gCurrentTask->idx].z;
    gXformVertsPtr[1].x = gCurrentTask->obj->pos.x - path[gCurrentTask->idx].x;
    gXformVertsPtr[1].y = gCurrentTask->obj->pos.y - 320.0f - path[gCurrentTask->idx].y;
    gXformVertsPtr[1].z = gCurrentTask->obj->pos.z - path[gCurrentTask->idx].z;
    a = path[gCurrentTask->idx + 1].dist - path[gCurrentTask->idx].dist;
    d = (gXformVertsPtr[0].x * gXformVertsPtr[1].x + gXformVertsPtr[0].y * gXformVertsPtr[1].y + gXformVertsPtr[0].z * gXformVertsPtr[1].z) * FloatRecipSafe(a) - a;
    if (d >= 0.0f) {
        if (++gCurrentTask->idx >= gCurrentTask->count - 1) {
            TaskSetNext((u32)ObjFlyPathExit, 0);
            return;
        }
        while ((a = path[gCurrentTask->idx + 1].dist - path[gCurrentTask->idx].dist) <= d) {
            d -= a;
            if (++gCurrentTask->idx >= gCurrentTask->count - 1) {
                TaskSetNext((u32)ObjFlyPathExit, 0);
                return;
            }
        }
        gXformVertsPtr[0].x = path[gCurrentTask->idx + 1].x - path[gCurrentTask->idx].x;
        gXformVertsPtr[0].y = path[gCurrentTask->idx + 1].y - path[gCurrentTask->idx].y;
        gXformVertsPtr[0].z = path[gCurrentTask->idx + 1].z - path[gCurrentTask->idx].z;
    }
    gCurrentTask->obj->rotY = AngleAtan2Lerp(gXformVertsPtr[0].x, gXformVertsPtr[0].z);
    gCurrentTask->obj->rotX = AngleAsinLerp(gXformVertsPtr[0].y * FloatRecipSafe(a));
    a = 0.0f;
    if (gCurrentTask->idx + 3 < gCurrentTask->count - 1) {
        i = gCurrentTask->idx - 1;
        if (i > 0) {
            gXformVertsPtr[0].x = path[i + 1].x - path[i].x;
            gXformVertsPtr[0].z = path[i + 1].z - path[i].z;
            a = (float)AngleAtan2Lerp(gXformVertsPtr[0].x, gXformVertsPtr[0].z) - (float)gCurrentTask->obj->rotY + a;
            for (i = 1; i < 3; i++) {
                gXformVertsPtr[0].x = path[gCurrentTask->idx + i + 1].x - path[gCurrentTask->idx + i].x;
                gXformVertsPtr[0].z = path[gCurrentTask->idx + i + 1].z - path[gCurrentTask->idx + i].z;
                a += (float)AngleAtan2Lerp(gXformVertsPtr[0].x, gXformVertsPtr[0].z) - (float)gCurrentTask->obj->rotY;
            }
            a *= 0.33333f;
        }
    }
    if (a > 2147483648.0f) {
        a -= 4294967296.0f;
    } else if (a < -2147483648.0f) {
        a += 4294967296.0f;
    }
    i = gFrameTicks * 59652325;
    if (a > 0.0f) {
        if ((gCurrentTask->obj->rotZ += i) > 0x1C71C728) {
            gCurrentTask->obj->rotZ = 0x1C71C728;
        }
    } else if (a < 0.0f) {
        if ((gCurrentTask->obj->rotZ -= i) < (s32)0xE38E38D8) {
            gCurrentTask->obj->rotZ = 0xE38E38D8;
        }
    } else if (gCurrentTask->obj->rotZ >= i) {
        gCurrentTask->obj->rotZ -= i;
    } else if (gCurrentTask->obj->rotZ <= -i) {
        gCurrentTask->obj->rotZ += i;
    } else {
        gCurrentTask->obj->rotZ = 0;
    }
    MtxEuler(&gCurrentTask->obj->rotX, gScratchMtx);
    s = gFrameTicks * gCurrentTask->speed;
    if (d > 0.0f) {
        s += d;
        gCurrentTask->obj->pos.x = path[gCurrentTask->idx].x + gScratchMtx[2] * s;
        gCurrentTask->obj->pos.y = path[gCurrentTask->idx].y + 320.0f + gScratchMtx[6] * s;
        gCurrentTask->obj->pos.z = path[gCurrentTask->idx].z + gScratchMtx[10] * s;
    } else {
        gCurrentTask->obj->pos.x += gScratchMtx[2] * s;
        gCurrentTask->obj->pos.y += gScratchMtx[6] * s;
        gCurrentTask->obj->pos.z += gScratchMtx[10] * s;
    }
    gSectionObjCounts[gCurrentTask->unk1C]--;
    if (CollGroundHeight(gCurrentTask->obj->pos.x, gCurrentTask->obj->pos.z, &gCurrentTask->unk1C, gObjGroundNormalPtr, &gCurrentTask->unk28, &gCurrentTask->unk34) != 1.1754942e-38f) {
        gCurrentTask->obj->unk8 = ObjFindTaggedInList(gCurrentTask->unk28, gCollHitCellIndex, gCurrentTask->unk1C, gCurrentTask->obj->unk8);
        gCurrentTask->obj->unk20 = gCurrentTask->unk28->unk8;
    }
    if (gCurrentTask->unk30 == 0 && CameraProgressDelta(gCurrentTask->obj->unk20) < 19200) {
        gCurrentTask->unk30 = 1;
        TaskCreate(ObjFlySoundTask, 0x2800);
    }
    gCurrentTask->obj->unk18 &= 0xFF00FFFF;
    gCurrentTask->obj->unk18 |= gCurrentTask->unk1C << 16;
    gSectionObjCounts[gCurrentTask->unk1C]++;
    TaskSetNext(gCurrentTask->callback, 1);
}
