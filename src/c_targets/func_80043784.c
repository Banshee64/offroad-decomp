/* kmc-flags: -g */
#include "offroad_types.h"

extern s32 D_80103A18;
extern s32 D_8012C504;
extern s32 D_8012C494;
extern s32 D_80090488;
extern s32 D_801038AC;
extern s32 D_800969B4;
extern u32 *D_8010600C;
extern void func_800434E0(s32 *, s32 *, s32 *);
extern float func_80042A30(float);
extern void func_800436F8(u32 *, u32, u32);
extern void func_80015160(void *);

typedef struct {
    s32 originX;
    s32 originY;
    s32 corner[4][3];
} FourCornerInput;

/* Transform four origin-relative corners and emit the packet's screen pairs. */
void func_80043784(FourCornerInput *input, u32 field4, u32 field38) {
    s32 phases[3];
    s32 transformed[3];
    s32 vector[3];
    float factor;

    phases[1] = D_8012C504;
    phases[0] = D_80103A18;
    phases[2] = D_8012C494;

#define PROJECT_CORNER(index, offset) { \
    s32 screenX, screenY, t; \
    vector[0] = input->corner[index][0] + input->originX - 256; \
    vector[1] = input->corner[index][1] + input->originY - 200; \
    vector[2] = input->corner[index][2]; \
    func_800434E0(transformed, vector, phases); \
    factor = func_80042A30((float)(transformed[2] + D_80090488) + 256.0f) * 256.0f; \
    if (factor < 0.0f) factor = -factor; \
    screenX = D_801038AC + 256; \
    D_8010600C[offset] = (s32)(factor * (float)transformed[0] + 0.01f) + screenX; \
    t = (s32)(factor * (float)transformed[1] + 0.01f); \
    screenY = D_800969B4 + 200; \
    D_8010600C[offset + 1] = t + screenY; }

    PROJECT_CORNER(0, 2);
    PROJECT_CORNER(1, 4);
    PROJECT_CORNER(2, 6);
    PROJECT_CORNER(3, 8);
#undef PROJECT_CORNER

    func_800436F8((u32 *)input, field4, field38);
    func_80015160(D_8010600C);
}
