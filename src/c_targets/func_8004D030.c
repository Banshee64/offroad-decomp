/* kmc-flags: -g */
#include "offroad_dma_matching.h"
extern u32 *gCurrentTask;
extern u8 D_80094960;
extern u32 D_800D52D8[];
extern void CameraMode2Task(void);
void CameraPickMode2Task(void)
{
    u32 index = gCurrentTask[5];
    D_80094960 = (D_80094960 & 0xF1) | 8;
    D_800D52D8[index] = 2;
    CameraMode2Task();
}
