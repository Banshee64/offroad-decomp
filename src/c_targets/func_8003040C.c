/* kmc-flags: -g */
#include "offroad_types.h"
extern float D_8006D9A8;   /* scale factor */
extern s32 D_80105FA0;     /* x extent */
extern s32 D_80096A90;     /* y extent */
extern void func_8002FDD0(s32, s32, void *);

/* Scale x/y by the extents times D_8006D9A8, then call func_8002FDD0. */
void func_8003040C(s32 x, s32 y, void * extra)
{
    func_8002FDD0((s32)((float)x * ((float)D_80105FA0 * D_8006D9A8)),
                  (s32)((float)y * ((float)D_80096A90 * D_8006D9A8)), extra);
}
