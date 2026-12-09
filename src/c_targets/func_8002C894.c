/* kmc-flags: -g */
#include "offroad_types.h"
typedef struct {
    u8 unk0[0x18];
    float vel[3];
} PieceTask;

typedef struct {
    u8 unk0[0x14];
    float unk14;
} Model;

typedef struct {
    u8 unk0[0x30];
    float pos[3];
    u8 unk3C[0x54 - 0x3C];
    Model *model;
    PieceTask *task;
} Obj;

typedef struct {
    u8 unk0[0x4];
    u32 callback;
    u8 unk8[0x18 - 0x8];
    s32 section;
    u8 unk1C[0x24 - 0x1C];
    s32 angle;
} Ctx;

extern Ctx *gCurrentTask; /* current scheduler context */
extern u8 gLaunchedPieceTemplate[];
extern s32 gFrameTicks;
extern Obj *ObjCloneCurrent(u8 *model, s32 slot);
extern float RandSignedA(void);
extern float AngleSinCosLerp(s32, float *);
extern void TaskSetNext(u32 callback, s32 delay);

/* Spawn a piece (model gLaunchedPieceTemplate) and give its task a random launch
   velocity (task vel) along the context angle, then move it one
   step. */
void ObjEmitLaunchedPiece(void)
{
    Obj *object = ObjCloneCurrent(gLaunchedPieceTemplate, gCurrentTask->section);
    PieceTask *task;

    if (object != 0 && (task = object->task) != 0) {
        float f = RandSignedA() /* launch speed, later reused for elapsed time */ * 23.466667f + 31.288889f;
        float s = AngleSinCosLerp(gCurrentTask->angle, &task->vel[0]);

        task->vel[1] = s;
        task->vel[2] = task->vel[0] * -11.733334f - f * s;
        task->vel[0] = task->vel[1] * -11.733334f + f * task->vel[0];
        task->vel[1] = RandSignedA() * 26.400002f + 52.800003f;
        f = (float)gFrameTicks;
        object->pos[0] += f * task->vel[0];
        object->pos[1] += f * task->vel[1] + object->model->unk14 * 0.67f;
        object->pos[2] += f * task->vel[2];
    }
    TaskSetNext(gCurrentTask->callback, 1);
}
