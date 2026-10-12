/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    float x, y, z;
} Vec3f;

extern u32 *D_80106000; /* current scheduler context */
extern s32 *D_8006D480; /* point list: count, then 4-float points */
extern Vec3f *D_8007F87C;
extern s32 func_800323F4(s32);
extern s32 func_80042868(float, float);
extern float func_80042A30(float);
extern s32 func_80042600(float);
extern void func_80043EBC(u32 callback, s32 delay);
extern void func_8002ACC8(void);

void func_8002AB20(void)
{
    if (func_800323F4(((s32 *)D_80106000[5])[8] - 0x10680) != 0) {
        u32 *context = D_80106000;
        u32 value = ((u8 *)context[5])[0x19];
        s32 *list;
        s32 count;
        float *p;
        float w;

        *(float *)(context + 11) = 156.44444f;
        *(float *)(context + 10) = 0.0f;
        list = D_8006D480;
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
        D_8007F87C->x = p[4] - p[0];
        D_8007F87C->y = p[5] - p[1];
        D_8007F87C->z = p[6] - p[2];
        w = p[7] - p[3];
        ((s32 *)D_80106000[5])[16] = func_80042868(D_8007F87C->x, D_8007F87C->z);
        ((s32 *)D_80106000[5])[15] = func_80042600(D_8007F87C->y * func_80042A30(w));
        ((s32 *)D_80106000[5])[17] = 0x1C71C728;
        ((u32 *)D_80106000[5])[5] &= ~0x11;
        func_80043EBC((u32)func_8002ACC8, 0);
        return;
    }
    func_80043EBC(D_80106000[1], 1);
}
