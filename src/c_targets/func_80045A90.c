/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    s32 time;
    float x;
    float z;
    s32 kind;
} Event801001A8; /* 16 bytes */

extern u32 *D_80106000; /* current scheduler context */
extern s32 D_800969AC;
extern s32 D_800D52D0;
extern float D_80080020[];
extern s32 D_80080048[];
extern Event801001A8 *D_801001A8;
extern u8 *D_80105FA8;
extern float func_80046888(void);
extern float func_800468B8(void);
extern void func_80045C44(s32);
extern s32 func_80046964(s32);
extern s32 func_800460BC(float, float, s32, s32, s32);
extern void func_80043EBC(u32 callback, s32 delay);

/* Scheduler task: every 600 ticks (context word 5), while D_800D52D0 < 15,
   on a coin flip pick a bucket from the D_80080020 thresholds and pass it
   to func_80045C44. Then, if the next timed event in D_801001A8 is due
   (before field 0x34 of D_80105FA8 + 4), spawn it (or one of its
   D_80080048[kind] variants) and advance past the group when spawning
   succeeds or the event is overdue. Re-arms itself for the next tick. */
void func_80045A90(void)
{
    s32 n;
    Event801001A8 *event;
    float roll;

    D_80106000[5] += D_800969AC;
    if ((s32)D_80106000[5] > 600) {
        D_80106000[5] = 0;
        if (D_800D52D0 < 15 && func_80046888() < 0.5f) {
            n = 0;
            roll = func_800468B8();
            while (D_80080020[n] < roll) {
                n++;
            }
            func_80045C44(n);
        }
    }
    if (D_801001A8->time != 0 && D_801001A8->time < *(s32 *)(D_80105FA8 + 0x34) + 4) {
        event = D_801001A8;
        n = D_80080048[event->kind];
        if (n != 0) {
            event += func_80046964(n);
        }
        if (func_800460BC(event->x, event->z, event->time, event->kind, 1) != 0
            || D_801001A8->time < *(s32 *)(D_80105FA8 + 0x34) - 3) {
            D_801001A8 += n + 1;
        }
    }
    func_80043EBC(D_80106000[1], 1);
}
