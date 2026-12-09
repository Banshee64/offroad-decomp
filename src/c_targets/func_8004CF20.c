/* kmc-flags: -g */
#include "offroad_dma_matching.h"
extern u32 *gCurrentTask;
extern u8 D_80094960;
extern u32 D_800D52D8[];
extern void CameraMode1Task(void);
void CameraPickMode1Task(void)
{
    u32 index = gCurrentTask[5];
    D_80094960 = (D_80094960 & 0xF1) | 4;
    D_800D52D8[index] = 1;
    CameraMode1Task();
}
