#include "offroad_rewards.h"

void func_800462F8(void) {
    int kind = currentSchedulerItem->unk14;
    int slot = currentSchedulerItem->unk1C;
    int y;
    int mode = D_8006DA10;
    int one = 1;
    OffroadSchedulerItem *task;
    __asm__ volatile("1:" : : "r"(slot), "r"(mode), "r"(one));
    if (mode == one || D_8006D0A0 != slot) {
        y = 262;
        if (mode == 1) y = 352;
        func_8002FB10(1);
        D_801033E0 = 32;
        D_80100130 |= 4;
        func_80030B00(256, y, D_80102218[slot][kind], D_80080038[kind]);
        func_8002FB10(0);
    }
    task = currentSchedulerItem;
    task->unk18 -= D_800969AC;
    if ((int)task->unk18 < 0) {
        D_80102218[slot][kind] = 0;
        do {
            kind++;
            if (kind >= 4) kind = 0;
        } while (kind != task->unk14 && D_80102218[slot][kind] == 0);
        if (D_80102218[slot][kind] == 0) {
            D_800959A0[slot] = 0;
            D_80101F84[slot] = 0;
            func_80043EBC(currentSchedulerItem->callback, -1);
            goto done;
        }
        task->unk14 = kind;
        task->unk18 += 120;
    }
    func_80043EBC(currentSchedulerItem->callback, 1);
done:
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
