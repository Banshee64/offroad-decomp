/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 D_8010011C;
extern s32 D_8015E63C;
extern s32 D_800969AC;
extern float D_8006EB58[];
extern float D_800963D4;
extern s32 D_80096180;
extern void func_8003CEC0(s32, float, float);

void func_8003CDDC(void)
{
    u32 index = D_8010011C;
    s32 remaining = D_8015E63C - D_800969AC;

    if (index < 8) {
        float from;
        float scale;
        float to;

        if (remaining <= 0) {
            remaining += 10;
            index++;
        }
        from = D_8006EB58[index];
        scale = (float)remaining * 0.1f;
        to = D_8006EB58[index + 1];
        D_8015E63C = remaining;
        D_8010011C = index;
        from -= to;
        D_800963D4 = to + from * scale + 10.0f;
    }
    func_8003CEC0(D_80096180, 0.0f, 0.0f);
}
