#include "offroad_rewards.h"

void func_80046624(OffroadRewardEntity *entity, int amount) {
    entity->nitro += amount;
    if (entity->nitro >= 100) entity->nitro = 99;
    entity->flags |= 0x01000000;
}
