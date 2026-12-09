/* kmc-flags: -g */
#include "offroad_types.h"
typedef struct {
    u8 unk0[0x14];
    float x, y, z;
    u8 unk20[0x24 - 0x20];
} TrackPoint; /* 0x24 bytes */

typedef struct {
    u8 unk0[0x8];
    s32 unk8;
    u8 unkC[0x30 - 0xC];
    float pos[3];
} Obj;

typedef struct {
    u8 unk0[0x14];
    Obj *obj;
    u32 section;
    u32 idx;
    TrackPoint *points;
    float speed;
    s32 timer;
} Ctx;

extern Ctx *gCurrentTask; /* current scheduler context */
extern float RandSignedA(void);
extern void TaskSetNext(u32 callback, s32 delay);
extern void ObjRiseDelay(void);

void ObjRiseReset(void)
{
    float t;

    gCurrentTask->obj->pos[1] = gCurrentTask->points[gCurrentTask->idx].y;
    gCurrentTask->obj->unk8 = 0;
    t = (RandSignedA() * 0.5f + 1.0f) * 31.288889f;
    gCurrentTask->timer = 1;
    gCurrentTask->speed = t;
    TaskSetNext((u32)ObjRiseDelay, 0);
}
