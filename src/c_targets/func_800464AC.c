#include "offroad_rewards.h"

void func_800464AC(OffroadRewardEntity *entity, int kind, int amount) {
    int slot;
    OffroadSchedulerItem *task;
    if (kind == REWARD_CASH) amount *= 4;
    D_80080028[kind](entity, amount);
    if (entity->flags & 2) {
        slot = func_8003142C(entity);
        func_800475FC(0x43B, 255, 1.0f, slot);
        D_80102218[slot][kind] += amount;
        if (!D_800959A0[slot]) {
            task = func_80043E6C(func_800462F8, 0x2800);
            if (task != 0) {
                task->unk18 = 120;
                task->unk14 = kind;
                task->unk1C = slot;
                D_800959A0[slot] = 1;
                D_80101F84[slot] = task;
                __asm__ volatile("1:");
            }
        } else {
            task = D_80101F84[slot];
            if (task != 0 && kind == task->unk14 && (int)task->unk18 < 60)
                task->unk18 = 60;
        }
    }
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
