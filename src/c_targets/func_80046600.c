#include "offroad_rewards.h"

void func_80046600(OffroadRewardEntity *entity, int amount) {
    entity->nitro += amount;
    if (entity->nitro >= 100) entity->nitro = 99;
}
