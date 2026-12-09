/* kmc-flags: -g */
#include "offroad_sound.h"

typedef struct {
    float x, y, z;
} Vec3f;

typedef struct {
    Vec3f pos;
    Vec3f rot;
} PathNode; /* 24 bytes */

typedef struct {
    u8 pad0[8];
    s32 unk8;
} Thing;

typedef struct Obj Obj;
struct Obj {
    u8 pad0[0x8];
    s32 unk8;
    u8 padC[0x4];
    s32 unk10;
    u32 unk14;
    u32 unk18;
    u8 pad1C[0x4];
    s32 unk20;
    u8 pad24[0xC];
    Vec3f pos;
    s32 rotX;
    s32 rotY;
    s32 rotZ;
    void *unk48;
    void *unk4C;
    void *unk50;
    u8 pad54[0x4];
    s32 unk58;
}; /* 0x5C bytes */

typedef struct Ctx Ctx;
struct Ctx {
    u8 pad0[0x4];
    u32 callback;
    u8 pad8[0xC];
    Obj *obj;
    s32 timer;
    PathNode *path;
    volatile s32 count; /* volatile: retail reloads it for the last-node index */
    s32 idx;
    s32 unk28;
    Thing *unk2C;
    s32 unk30;
    s32 sound;
}; /* 0x38 bytes */

extern Ctx *gCurrentTask; /* current scheduler context */
extern u32 gObjFlagHasTask;
extern s32 gObjGroundNormalPtr, gCollHitCellIndex;
extern s32 ObjFollowKeyframes(s32, float, s32);
extern void ObjFree(Obj *);
extern void ObjListMoveToLinked(Obj *);
extern float CollGroundHeightSkip(float, float, s32 *, s32, Thing **, s32 *);
extern s32 ObjFindTaggedInList(Thing *, s32, s32, s32);
extern s32 CameraProgressDelta(s32);
extern void TaskSetNext(u32 callback, s32 delay);

/* Ground-following object task (sibling of ObjPathLeaderStep): ends when
 * ObjFollowKeyframes reports the object expired, otherwise snaps the object to
 * the surface, starts sound 141 once it is within 12800 units, and stores
 * the surface cell in bits 16-23 of unk18. One register variable holds
 * both the expiry result and the 0x80000000 mask, as in retail. */
void ObjPathFollowerStep(void)
{
    float t;
    s32 type;
    register u32 bits;
    s32 unused[2];

    bits = ObjFollowKeyframes(2, 0.5f, 5);
    if (bits != 0) {
        gCurrentTask->obj->unk14 &= ~gObjFlagHasTask;
        gCurrentTask->obj->unk58 = 0;
        ObjFree(gCurrentTask->obj);
        TaskSetNext(gCurrentTask->callback, -1);
        return;
    }
    if (CollGroundHeightSkip(gCurrentTask->obj->pos.x, gCurrentTask->obj->pos.z, &gCurrentTask->unk28, gObjGroundNormalPtr, &gCurrentTask->unk2C, &gCurrentTask->unk30) != 1.1754942e-38f) {
        type = ObjFindTaggedInList(gCurrentTask->unk2C, gCollHitCellIndex, gCurrentTask->unk28, gCurrentTask->obj->unk10);
        bits = 0x80000000;
        if (type < 0 && !(gCurrentTask->obj->unk10 & bits)) {
            ObjListMoveToLinked(gCurrentTask->obj);
        }
        if (gCurrentTask->obj->unk10 & bits) {
            if (gCurrentTask->obj->unk10 != type) {
                gCurrentTask->obj->unk8 = gCurrentTask->obj->unk10;
            }
        }
        gCurrentTask->obj->unk10 = type;
        gCurrentTask->obj->unk20 = gCurrentTask->unk2C->unk8;
    }
    t = CameraProgressDelta(gCurrentTask->obj->unk20);
    if (t > 0.0f) {
        t *= 0.5f;
    }
    if (gCurrentTask->sound == 0) {
        if (t < 0.0f ? -t < 12800.0f : t < 12800.0f) {
            gCurrentTask->sound = SoundPlayInOwnSlot(141);
        }
    }
    gCurrentTask->obj->unk18 &= 0xFF00FFFF;
    gCurrentTask->obj->unk18 |= gCurrentTask->unk28 << 16;
    TaskSetNext(gCurrentTask->callback, 1);
}
