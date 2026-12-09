/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 gPadEnableMask;
extern s32 RacerPlayerIndex(void);
extern float RacerTrackHeadingDiff(u32 *);
extern u32 *TaskCreateRaw(void (*)(void), u32);
extern void CameraMode1Task(void);

void func_80003CC8(u32 *object)
{
    s32 value = RacerPlayerIndex();
    float angle;

    object[0] |= 0x10;
    angle = RacerTrackHeadingDiff(object);
    ((float *)object)[68] = angle;
    if (angle < 0.0f) {
        ((float *)object)[41] = -0.36f;
        ((float *)object)[68] = angle + 360.0f;
    } else {
        ((float *)object)[41] = 0.36f;
        ((float *)object)[68] = 360.0f - angle;
    }
    if (object[0] & 0x800) {
        ((float *)object)[31] *= -0.25f;
        ((float *)object)[33] *= -0.25f;
    }
    if (object[0] & 2) {
        u32 *task = TaskCreateRaw(CameraMode1Task, 0xC00);

        task[5] = value;
        gPadEnableMask &= 0xBF8FFFFF;
    }
}
