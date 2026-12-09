/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    float x, y, z;
} Vec3f;

extern u32 *gCurrentTask; /* current scheduler context */
extern s32 *gFlyPathPoints; /* point list: count, then 4-float points */
extern Vec3f *gXformVertsPtr;
extern s32 RaceAnyPlayerPast(s32);
extern s32 AngleAtan2Lerp(float, float);
extern float FloatRecipSafe(float);
extern s32 AngleAsinLerp(float);
extern void TaskSetNext(u32 callback, s32 delay);
extern void ObjFlyPathStep(void);

void ObjFlyPathStartTask(void)
{
    if (RaceAnyPlayerPast(((s32 *)gCurrentTask[5])[8] - 0x10680) != 0) {
        u32 *context = gCurrentTask;
        u32 value = ((u8 *)context[5])[0x19];
        s32 *list;
        s32 count;
        float *p;
        float w;

        *(float *)(context + 11) = 156.44444f;
        *(float *)(context + 10) = 0.0f;
        list = gFlyPathPoints;
        *(context + 9) = 0;
        *(context + 12) = 0;
        *(context + 13) = -1;
        *(context + 7) = value;
        count = *list++;
        *(context + 15) = (u32)list;
        *(context + 16) = 0;
        *(context + 14) = count;
        p = (float *)context[15];
        ((float *)context[5])[12] = p[0];
        ((float *)context[5])[13] = p[1] + 320.0f;
        ((float *)context[5])[14] = p[2];
        gXformVertsPtr->x = p[4] - p[0];
        gXformVertsPtr->y = p[5] - p[1];
        gXformVertsPtr->z = p[6] - p[2];
        w = p[7] - p[3];
        ((s32 *)gCurrentTask[5])[16] = AngleAtan2Lerp(gXformVertsPtr->x, gXformVertsPtr->z);
        ((s32 *)gCurrentTask[5])[15] = AngleAsinLerp(gXformVertsPtr->y * FloatRecipSafe(w));
        ((s32 *)gCurrentTask[5])[17] = 0x1C71C728;
        ((u32 *)gCurrentTask[5])[5] &= ~0x11;
        TaskSetNext((u32)ObjFlyPathStep, 0);
        return;
    }
    TaskSetNext(gCurrentTask[1], 1);
}
