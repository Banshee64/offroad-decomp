/* Matched 2026-12-03 (pass 48; parked draft history: git d3629fb,
 * src/nonmatching/parked/ObjPathSpawnerStep.c). Evidence-backed form, per the
 * user's ruling: the launch step (scale v[6], set v[8], step the position by
 * f) is a do { } while (0) macro, OBJ_LAUNCH. Retail's registers require it:
 * flow.c counts references inside a loop note twice, so object reaches
 * 15 refs over 36 insns (global.c priority 1.25) against v's 12 over 30
 * (1.20) and takes s0, as retail does; without the wrapper v wins 0.80 to
 * 0.75 and the two pointers swap s0/s1 (16 words). Only this region works
 * (1 of 56 statement runs), and the wrapper fixes no other parked draft.
 * Earlier notes on the rest of the function (one-line statements for the
 * -g hazard nops, the shared `f = FRAME_TICKS_ELEM` line) still apply. */
/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_object.h"
#include "offroad_race.h"
#include "offroad_collision.h"
#include "offroad_draw.h"

extern s32 gObjGroundNormalPtr;
extern u8 gLaunchedPieceTemplate[];
extern s32 ObjFollowKeyframes(s32, float, s32);
extern s32 CameraProgressDelta(s32);

/* OBJ_LAUNCH's gFrameTicks read: retail keeps the load after the velocity
 * store, which GCC 2.7 does only for an in-struct (or array element) read,
 * so it reads the scalar through a one-member record view. */
#define FRAME_TICKS_ELEM (((struct { s32 ticks; } *)&gFrameTicks)->ticks)
#define CTX TASK_CTX(ObjPathSpawnerCtx)
#define OBJ TASK_CTX(ObjPathSpawnerCtx)->path.obj

/* Scheduler task for an object that sheds pieces: two timetables
   (dropTimes and soundTimes, compared with the key index) toggle shedding
   and allow restarting its sound; it follows the ground, plays
   sound 84 louder when nearer (within 25600), and while shedding spawns
   gLaunchedPieceTemplate pieces thrown back along its heading. Stops when
   ObjFollowKeyframes says so. */
/* Scale the x velocity, set z, and step the position by f. */
#define OBJ_LAUNCH(pos, vel, s, up, f, c) do { \
    c = (vel)[0] * -11.7333336f; \
    (vel)[0] = c; \
    f = FRAME_TICKS_ELEM; (vel)[2] = (s) * 11.7333336f; (pos).x += f * c; \
    (pos).y += f * (up); \
    (pos).z += f * (vel)[2]; \
} while (0)

void ObjPathSpawnerStep(void)
{
    float dist;

    if (ObjFollowKeyframes(2, 0.5f, 0)) {
        OBJ->flags &= ~gObjFlagHasTask;
        OBJ->task = 0;
        TaskSetNext(CTX->path.callback, -1);
        return;
    }
    if (*CTX->dropTimes < CTX->path.idx) {
        CTX->dropTimes++;
        CTX->shedding ^= 1;
    }
    if (*CTX->soundTimes < CTX->path.idx) {
        CTX->soundTimes++;
        CTX->path.sound = CTX->path.sound == 0;
    }
    gSectionObjCounts[CTX->path.section]--;
    if (CollGroundHeightSkip(OBJ->pos.x, OBJ->pos.z, &CTX->path.section, (void *)gObjGroundNormalPtr, &CTX->path.groundHit, &CTX->path.groundKey) != 1.17549421e-38f) { /* gObjGroundNormalPtr holds the normal buffer address */
        OBJ->slot = ObjFindTaggedInList(CTX->path.groundHit, gCollHitCellIndex, CTX->path.section, OBJ->slot);
        OBJ->progress = CTX->path.groundHit->progress;
    }
    OBJ->tag &= 0xFF00FFFF;
    OBJ->tag |= CTX->path.section << 16;
    gSectionObjCounts[CTX->path.section]++;
    dist = CameraProgressDelta(OBJ->progress);
    if (CTX->path.sound == 0) {
        dist = (dist < 0.0f) ? -dist : dist;
        if (dist < 25600.0f) {
            dist = dist * 0.00625f + 95.0f;
            CTX->path.sound = SoundPlayScaled(84, (s32)dist, 1.0f);
            CTX->soundTimes++;
        }
    }
    if (CTX->shedding != 0) {
        SceneObject *object = ObjSpawnDropAtCurrent(gLaunchedPieceTemplate, CTX->path.section);
        SceneTask *v;

        if (object != 0 && (v = object->task) != 0) {
            float up = -35.2000008f;
            float yawSin;
            float f;
            float c;

            v->vel[1] = up;
            yawSin = AngleSinCosLerp(OBJ->angle[1], &v->vel[0]);
            OBJ_LAUNCH(object->pos, v->vel, yawSin, up, f, c);
        }
    }
    TaskSetNext(CTX->path.callback, 1);
}
