/* kmc-flags: -g */
#include "offroad_types.h"
typedef struct {
    u8 unk0[0x14];
    float x, y, z;
    u8 unk20[0x24 - 0x20];
} TrackPoint; /* 0x24 bytes */

typedef struct {
    u8 unk0[0x40];
    s32 count;
    TrackPoint points[1];
} SectionData;

typedef struct {
    u8 unk0[0xC];
    SectionData *data;
} Section; /* 16 bytes */

typedef struct {
    u8 unk0[0x8];
    u32 unk8;
    u8 unkC[0x18 - 0xC];
    signed char unk18;
    u8 unk19;
    u8 unk1A[0x3C - 0x1A];
    u32 angle[3];
} Obj;

typedef struct {
    u8 unk0[0x14];
    Obj *obj;
    u32 section;
    u32 idx;
    TrackPoint *points;
    u8 unk24[0x2C - 0x24];
    u32 unk2C;
    u8 unk30[0x3C - 0x30];
    u32 unk3C;
    float unk40;
    float velX;
    float speed;
    float velZ;
} Ctx;

extern Ctx *gCurrentTask; /* current scheduler context */
extern void TaskSetNext(u32 callback, s32 delay);
extern Section *gTrackSections;
extern float AngleSinCosLerp(s32, float *);
extern void ObjSlideLoopReset(void);

/* Same as ObjSlideLoopFastTask with different speed/limit constants. */
void ObjSlideLoopSlowTask(void)
{
    Ctx *context = gCurrentTask;
    SectionData *data;
    s32 base;
    s32 count;

    context->section = context->obj->unk19;
    base = context->obj->unk18;
    context->idx = base;
    data = gTrackSections[context->section].data;
    count = data->count - base - 1;
    context->points = data->points;
    context->idx = count;
    context->unk2C = context->obj->unk8;
    context->speed = 27.377777f;
    context->velX = context->speed * AngleSinCosLerp(context->obj->angle[1], &context->velZ);
    context->velZ = context->velZ * context->speed;
    gCurrentTask->unk3C = 0x7D00;
    gCurrentTask->unk40 = 8960.0f;
    TaskSetNext((u32)ObjSlideLoopReset, 0);
}
