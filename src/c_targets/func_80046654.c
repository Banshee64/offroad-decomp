#include "offroad_rewards.h"

void func_80046654(OffroadRewardEntity *entity, int amount) {
    int slot = func_8003142C(entity);
    if (entity == &D_80103BF0[D_800D5310[slot]])
        D_80097168[slot] += amount;
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
