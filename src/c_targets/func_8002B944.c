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
    s32 unk8;
    u8 unkC[0x18 - 0xC];
    signed char unk18;
    u8 unk19;
    u8 unk1A[0x5C - 0x1A];
    u32 alpha;
} Obj;

typedef struct {
    u8 unk0[0x14];
    Obj *obj;
    u32 section;
    u32 idx;
    TrackPoint *points;
    float speed;
    s32 timer;
    s32 unk2C;
} Ctx;

extern Ctx *gCurrentTask; /* current scheduler context */
extern void TaskSetNext(u32 callback, s32 delay);
extern Section *gTrackSections;
extern void ObjRiseReset(void);

void ObjRiseLoopTask(void)
{
    SectionData *data;
    s32 value;
    s32 count;

    gCurrentTask->section = gCurrentTask->obj->unk19;
    gCurrentTask->idx = gCurrentTask->obj->unk18;
    gCurrentTask->obj->alpha = 0x600000A0;
    data = gTrackSections[gCurrentTask->section].data;
    count = data->count - gCurrentTask->idx - 1;
    gCurrentTask->points = data->points;
    gCurrentTask->idx = count;
    value = gCurrentTask->obj->unk8;
    if (value < 0) {
        /* A KSEG0 pointer (negative as s32) instead of an index. */
        value = ((s16 *)value)[12];
    }
    gCurrentTask->unk2C = value;
    TaskSetNext((u32)ObjRiseReset, 0);
}
