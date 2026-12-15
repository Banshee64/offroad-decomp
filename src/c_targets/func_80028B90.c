/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_object.h"
#include "offroad_race.h"
#include "offroad_draw.h"

extern s32 RaceAnyPlayerPast(s32);
extern void ObjFreeAndExit(SceneObject *);
extern s32 CameraProgressDelta(s32);

/* Thread for a flying object (ctx->obj): waits until RaceAnyPlayerPast
   accepts its progress minus 28800, then each frame advances 109.51 units
   per tick along its matrix's third column (distance in ctx->dist),
   spinning angle[2] once past 11520 and starting sound 87 (handle in
   ctx->sound) once CameraProgressDelta reports 20800 or less. Hands the
   object to ObjFreeAndExit after 51200. */
void ObjFlySpinTask(void)
{
    ObjFlySpinCtx *ctx = TASK_CTX(ObjFlySpinCtx);
    SceneObject *obj = ctx->obj;
    float step;
    float dist;
    s32 k;
    s32 n;

    ctx->dist = 0;
    obj->angle[0] = 0x01C71C72;
    obj->flags &= ~0x11;
wait:
    TaskWait(0, 1);
    if (!RaceAnyPlayerPast((s32)((float)obj->progress - 28800.0f))) {
        goto wait; /* a do-while schedules the wait differently */
    }
    ctx->sound = 0;
fly:
    TaskWait(0, 1);
    if ((float)ctx->dist >= 51200.0f) {
        ObjFreeAndExit(obj);
        return;
    }
    step = (float)gFrameTicks * 109.51f;
    dist = (float)ctx->dist + step;
    ctx->dist = (s32)dist;
    n = obj->angle[2];
    if (!(dist < 11520.0f)) {
        for (k = 0; k < gFrameTicks; k++) {
            n += 0x02222223;
        }
        obj->angle[2] = n;
    }
    n = CameraProgressDelta(obj->progress);
    if (ctx->sound == 0 && !((float)n > 20800.0f)) {
        ctx->sound = SoundPlayInOwnSlot(87);
    }
    MtxEuler(obj->angle, gScratchMtx->m);
    obj->pos.x += gScratchMtx->m[0][2] * step;
    obj->pos.y += gScratchMtx->m[1][2] * step;
    obj->pos.z += gScratchMtx->m[2][2] * step;
    goto fly; /* as a C loop, loop weighting reallocates the registers */
}
