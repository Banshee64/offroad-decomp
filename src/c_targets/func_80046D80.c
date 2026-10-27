/* kmc-flags: -g */
#include "offroad_types.h"
extern void func_80046E3C(void), func_80053040(s32), func_8005328C(s32);
extern s32 D_8008183C, D_80081844;
/* D_800D530C is volatile here as in func_80032630/func_80035890; the volatile
   store is also why retail leaves the first jal delay slot empty (reorg treats
   a volatile reference as a resource conflict and stops its backward scan). */
extern volatile s32 D_800D530C;
extern s32 D_80103AF4, D_800D5924, D_80096A40, D_800971DC;

/* Reset the audio levels from the music and effects settings. */
void func_80046D80(void)
{
    float primary, secondary, effects;

    func_80046E3C();
    primary = D_8008183C * 250.0f / 10.0f;
    secondary = D_8008183C * 255.0f / 10.0f;
    effects = D_80081844 * 255.0f / 10.0f;
    D_800D530C = 0;
    D_80103AF4 = 0;
    D_800D5924 = primary;
    D_80096A40 = secondary;
    D_800971DC = effects;
    func_80053040(127);
    func_8005328C(127);
}
