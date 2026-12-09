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
    u8 unk0[0x14];
    u32 flags;
    u8 unk18;
    u8 unk19;
    u8 unk1A[0x20 - 0x1A];
    s32 progress;
    u8 unk24[0x30 - 0x24];
    Vec3f pos;
    s32 angle[3];
} Obj;

typedef struct {
    u8 unk0[0x4];
    u32 callback;
    u8 unk8[0x14 - 0x8];
    Obj *obj;
    u8 unk18[0x1C - 0x18];
    u32 unk1C;
    u8 unk20[0x24 - 0x20];
    s32 unk24;
    float unk28;
    float speed;
    s32 unk30;
    s32 unk34;
    s32 count;
    PathNode *path;
    s32 idx;
} Ctx;

extern Ctx *gCurrentTask; /* current scheduler context */
/* Read as an array: an [0] load stays after the context field stores
   (a plain scalar global load would be scheduled above them). */
extern s32 *gFlyPathPoints[]; /* point list: count, then 4-float points */
extern Vec3f *gXformVertsPtr;
extern s32 RaceAnyPlayerPast(s32);
extern s32 AngleAtan2Lerp(float, float);
extern float FloatRecipSafe(float);
extern s32 AngleAsinLerp(float);
extern void TaskSetNext(u32 callback, s32 delay);
extern void ObjFlyPathStep(void);

void ObjFlyPathStartTask(void)
{
    if (RaceAnyPlayerPast(gCurrentTask->obj->progress - 0x10680) != 0) {
        Ctx *context = gCurrentTask;
        u32 value = context->obj->unk19;
        s32 *list;
        s32 count;
        PathNode *p;
        float w;

        context->speed = 156.44444f;
        context->unk28 = 0.0f;
        list = gFlyPathPoints[0];
        context->unk24 = 0;
        context->unk30 = 0;
        context->unk34 = -1;
        context->unk1C = value;
        count = *list++;
        context->path = (PathNode *)list;
        context->idx = 0;
        context->count = count;
        p = context->path;
        context->obj->pos.x = p[0].x;
        context->obj->pos.y = p[0].y + 320.0f;
        context->obj->pos.z = p[0].z;
        gXformVertsPtr->x = p[1].x - p[0].x;
        gXformVertsPtr->y = p[1].y - p[0].y;
        gXformVertsPtr->z = p[1].z - p[0].z;
        w = p[1].dist - p[0].dist;
        gCurrentTask->obj->angle[1] = AngleAtan2Lerp(gXformVertsPtr->x, gXformVertsPtr->z);
        gCurrentTask->obj->angle[0] = AngleAsinLerp(gXformVertsPtr->y * FloatRecipSafe(w));
        gCurrentTask->obj->angle[2] = 0x1C71C728;
        gCurrentTask->obj->flags &= ~0x11;
        TaskSetNext((u32)ObjFlyPathStep, 0);
        return;
    }
    TaskSetNext(gCurrentTask->callback, 1);
}
