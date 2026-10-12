/* kmc-flags: -g */
#include "offroad_types.h"
extern s32 D_80081844;
extern s32 D_800971DC;

/* Scale a 0..10 setting to 0..255. */
void func_80047594(void)
{
    D_800971DC = (s32)((float)D_80081844 * 255.0f / 10.0f);
}
