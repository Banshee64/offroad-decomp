#include "offroad_rewards.h"

void RewardSuperNitro(OffroadRewardEntity *entity, int amount) {
    entity->nitro += amount;
    if (entity->nitro >= 100) entity->nitro = 99;
    entity->flags |= 0x01000000;
}
