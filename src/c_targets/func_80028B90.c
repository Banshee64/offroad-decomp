/* kmc-flags: -g */
#include "offroad_sound.h"

typedef struct {
    float x, y, z;
} Vec3f;

typedef struct {
    u8 pad0[0x14];
    u32 flags;
    u8 pad18[0x20 - 0x18];
    s32 progress;
    u8 pad24[0x30 - 0x24];
    Vec3f pos;
    s32 angle[3];
} SceneObject;

typedef struct {
    u8 pad0[0x14];
    SceneObject *obj;
    s32 dist;
    s32 sound;
} Task;

extern Task *gCurrentTask; /* current scheduler context */
extern s32 gFrameTicks;
extern float *gScratchMtx; /* 3x4 matrix */
extern void TaskWait(s32, s32);
extern s32 RaceAnyPlayerPast(s32);
extern void ObjFreeAndExit(SceneObject *);
extern s32 CameraProgressDelta(s32);
extern void MtxEuler(s32 *, float *);

/* Thread for a flying object (ctx->obj): waits until RaceAnyPlayerPast
   accepts its progress minus 28800, then each frame advances 109.51 units
   per tick along its matrix's third column (distance in ctx->dist),
   spinning angle[2] once past 11520 and starting sound 87 (handle in
   ctx->sound) once CameraProgressDelta reports 20800 or less. Hands the
   object to ObjFreeAndExit after 51200. */
void ObjFlySpinTask(void)
{
    Task *ctx = gCurrentTask;
    SceneObject *obj = ctx->obj;
    float step;
    float d;
    s32 k;
    s32 n;

    ctx->dist = 0;
    obj->angle[0] = 0x01C71C72;
    obj->flags &= ~0x11;
wait:
    TaskWait(0, 1);
    if (!RaceAnyPlayerPast((s32)((float)obj->progress - 28800.0f))) {
        goto wait;
    }
    ctx->sound = 0;
fly:
    TaskWait(0, 1);
    if ((float)ctx->dist >= 51200.0f) {
        ObjFreeAndExit(obj);
        return;
    }
    step = (float)gFrameTicks * 109.51f;
    d = (float)ctx->dist + step;
    ctx->dist = (s32)d;
    n = obj->angle[2];
    if (!(d < 11520.0f)) {
        for (k = 0; k < gFrameTicks; k++) {
            n += 0x02222223;
        }
        obj->angle[2] = n;
    }
    n = CameraProgressDelta(obj->progress);
    if (ctx->sound == 0 && !((float)n > 20800.0f)) {
        ctx->sound = SoundPlayInOwnSlot(87);
    }
    MtxEuler(obj->angle, gScratchMtx);
    obj->pos.x += gScratchMtx[2] * step;
    obj->pos.y += gScratchMtx[6] * step;
    obj->pos.z += gScratchMtx[10] * step;
    goto fly;
}
