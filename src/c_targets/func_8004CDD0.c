/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern u8 D_80094960;
extern s32 D_800D52D8[];
extern void CameraMode0Task(void);
extern void TaskExit(void);

void CameraPickMode0Task(void)
{
    D_80094960 = (D_80094960 & 0xF1) | 2;
    D_800D52D8[gCurrentTask[5]] = 0;
    CameraMode0Task();
    TaskExit();
}
