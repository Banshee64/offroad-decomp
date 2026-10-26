/* kmc-flags: -g */
#include "offroad_types.h"

extern int D_80102210, D_8006DA10;
extern u32 D_8006D008;
extern volatile u32 D_800903BC[];
extern void func_8004CDD0(void), func_8004CF20(void), func_8004D030(void);
extern void func_80048188(void);
extern OffroadSchedulerItem *func_80043CF0(OffroadSchedulerCallback, u32);
extern OffroadSchedulerItem *func_80043E28(OffroadSchedulerCallback, u32);

/* Debug: per-controller buttons spawn the camera/replay helper threads. */
void func_800110B0(void) {
    int i;
    u32 first, second;
    u32 pad[2]; /* unused local: retail frame has 8 spare bytes */
    volatile u32 *flags;
    OffroadSchedulerCallback entry;
    OffroadSchedulerItem *item;

    if (D_80102210 != 3) return;
    if (!(D_8006D008 & 1)) return;
    i = 0;
    if (D_8006DA10 <= 0) return;
    first = 0x00100000;
    second = 0x00200000;
    flags = D_800903BC;
loop:
    if (*flags & first) entry = func_8004CDD0;
    else if (*flags & second) entry = func_8004CF20;
    else if (*flags & 0x00400000) entry = func_8004D030;
    else goto extra;
    item = func_80043CF0(entry, 2);
    item->unk14 = i;
extra:
    if ((*flags & 0x00020000) && D_8006DA10 < 2) func_80043E28(func_80048188, 2);
    i++;
    flags++;
    if (i < D_8006DA10) goto loop;
}

void func_800111E4(void) {
}
