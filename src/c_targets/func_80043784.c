#include "offroad_scheduler_matching.h"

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

#ifdef OFFROAD_HOST_TEST
#define LOAD_FIRST_PROJECTION_SCALE(value) ((value) = 256.0f)
#else
#define LOAD_FIRST_PROJECTION_SCALE(value) \
    __asm__ volatile("lui $1, 0x4380\n\tmtc1 $1, %0\n\tnop" : "=f"(value) : : "$1")
#endif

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
    void *packet;
    float factor;
#ifdef OFFROAD_HOST_TEST
    s32 screenX, screenY;
    float firstCoordinate, firstBias, firstScale;
#else
    register s32 screenX __asm__("$3");
    register s32 screenY __asm__("$2");
    register float firstCoordinate __asm__("$f0");
    register float firstBias __asm__("$f22");
    register float firstScale __asm__("$f20");
#endif

    phases[1] = D_8012C504;
    phases[0] = D_80103A18;
    phases[2] = D_8012C494;

#define PROJECT_CORNER(index, offset) \
    vector[0] = input->corner[index][0] + input->originX - 256; \
    vector[1] = input->corner[index][1] + input->originY - 200; \
    vector[2] = input->corner[index][2]; \
    func_800434E0(transformed, vector, phases); \
    factor = func_80042A30((float)(transformed[2] + D_80090488) + firstScale) * firstScale; \
    if (factor < 0.0f) factor = -factor; \
    screenX = D_801038AC + 256; \
    D_8010600C[offset] = (s32)(factor * (float)transformed[0] + 0.01f) + screenX; \
    screenY = D_800969B4 + 200; \
    D_8010600C[offset + 1] = (s32)(factor * (float)transformed[1] + 0.01f) + screenY

    vector[0] = input->corner[0][0] + input->originX - 256;
    vector[1] = input->corner[0][1] + input->originY - 200;
    vector[2] = input->corner[0][2];
    func_800434E0(transformed, vector, phases);
    screenY = transformed[2];
    screenX = D_80090488;
    LOAD_FIRST_PROJECTION_SCALE(firstScale);
    screenY += screenX;
    factor = func_80042A30((float)screenY + firstScale) * firstScale;
    if (factor < 0.0f) factor = -factor;
    firstCoordinate = factor * (float)transformed[0];
    firstBias = 0.01f;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("nop" : : "f"(firstBias));
#endif
    screenX = D_801038AC + 256;
    D_8010600C[2] = (s32)(firstCoordinate + firstBias) + screenX;
    screenY = D_800969B4 + 200;
    D_8010600C[3] = (s32)(factor * (float)transformed[1] + firstBias) + screenY;

    PROJECT_CORNER(1, 4);
    PROJECT_CORNER(2, 6);
    vector[0] = input->corner[3][0] + input->originX - 256;
    vector[1] = input->corner[3][1] + input->originY - 200;
    vector[2] = input->corner[3][2];
    func_800434E0(transformed, vector, phases);
    factor = func_80042A30((float)(transformed[2] + D_80090488) + firstScale) * firstScale;
    if (factor < 0.0f) factor = -factor;
    screenX = D_801038AC + 256;
    D_8010600C[8] = (s32)(factor * (float)transformed[0] + 0.01f) + screenX;
    screenX = D_800969B4 + 200;
    screenY = (s32)(factor * (float)transformed[1] + 0.01f);
    D_8010600C[9] = screenY + screenX;
#undef PROJECT_CORNER

    func_800436F8((u32 *)input, field4, field38);
    packet = D_8010600C;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("nop" : : "r"(packet));
#endif
    func_80015160(packet);
#ifndef OFFROAD_HOST_TEST
    SCHEDULER_VOID_RETURN_BARRIER();
#endif
}
SCHEDULER_RETURN_TAIL();
