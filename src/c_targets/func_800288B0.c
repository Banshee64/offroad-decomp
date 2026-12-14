/* Fly-off thread for an object: pushes it away along its heading, then each
   frame advances it by the frame time and, once past 35200 units, banks and
   rolls it toward the limits with branch-free steps. The roll steps assign
   `roll` in each arm and finish with `roll += cur` (GCC cross-jumps the
   shared tail), the yaw step keeps its compare in `t` so fold cannot turn
   `-t & k` back into a branch, and the late arms subtract a `turn`
   variable (subu) rather than a literal. */
/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_object.h"

extern ObjFlyBankCtx *gCurrentTask; /* current scheduler context */
extern Camera *gCamera;
extern s32 gTrackStartCamPos[];
extern s32 gFrameTicks;
extern s32 gRaceStarted;
extern s32 gTrack;
extern float *gScratchMtx; /* 3x4 matrix */
extern float AngleSinCosLerp(s32, float *);
extern void TaskWait(s32, s32);
extern void ObjFreeAndExit(SceneObject *);
extern void MtxEuler(s32 *, float *);

/* Thread for an object launched past the camera: places it 12800 units
   back along its heading, waits for gRaceStarted, plays sound 84, then flies
   it 195.56 units per tick (distance in ctx->dist), banking and
   turning by 0xB60B61 per tick once past 35200 (bank in ctx->bank,
   direction by gTrack), until 80000, then hands it to ObjFreeAndExit. */
void ObjFlyBankTask(void)
{
    ObjFlyBankCtx *ctx = gCurrentTask;
    SceneObject *obj;
    float yawCos;
    float yawSin;
    float step;
    float d;
    s32 k;
    s32 bank;
    s32 roll;
    s32 turn;
    s32 cur;
    s32 yaw;
    s32 t;

    ctx->bank = 0;
    ctx->dist = 0;
    obj = ctx->obj;
    obj->pos.z -= (float)gTrackStartCamPos[1] - gCamera->eye.z;
    yawSin = AngleSinCosLerp(obj->angle[1], &yawCos);
    d = yawSin * 12800.0f;
    obj->pos.x -= d;
    yawCos *= 12800.0f;
    obj->pos.z -= yawCos;
    obj->flags &= ~0x11;
    do {
        TaskWait(0, 1);
    } while (gRaceStarted == 0);
    SoundPlayScaled(84, 224, 1.0f);
    goto start;
fly: /* goto-entered loop */
    TaskWait(0, 1);
start:
    if ((float)ctx->dist >= 80000.0f) {
        ObjFreeAndExit(obj);
        return;
    }
    step = (float)gFrameTicks * 195.559998f;
    d = (float)ctx->dist + step;
    bank = ctx->bank;
    k = gFrameTicks - 1;
    ctx->dist = (s32)d;
    if (!(d < 35200.0f)) {
    turning:
        roll = 0;
        cur = obj->angle[2];
        if (bank <= 0x4000001A) {
            yaw = obj->angle[0];
            turn = 0xB60B61;
            if (gTrack == 4) {
                turn = -0xB60B61;
                roll = -(cur > (s32)0xD5555544) & turn;
                roll += cur;
            } else {
                if (cur <= 0x2AAAAABB) {
                    roll = 0xB60B61;
                }
                roll += cur;
            }
            bank += 0xB60B61;
            turn += obj->angle[1];
            t = yaw <= 0x11C71C78;
            obj->angle[0] = (-t & 0xB60B61) + yaw;
            obj->angle[1] = turn;
        } else {
            turn = 0xB60B61;
            if (gTrack == 4) {
                if (cur < 0) {
                    roll = cur + turn;
                }
            } else if (cur > 0) {
                roll = cur - turn;
            }
        }
        obj->angle[2] = roll;
        if (--k >= 0) {
            goto turning; /* a do-while changes the block layout */
        }
        ctx->bank = bank;
    }
    MtxEuler(obj->angle, gScratchMtx);
    obj->pos.x += gScratchMtx[2] * step;
    obj->pos.y += gScratchMtx[6] * step;
    obj->pos.z += gScratchMtx[10] * step;
    goto fly;
}
