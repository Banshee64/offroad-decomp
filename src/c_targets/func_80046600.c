#include "offroad_rewards.h"

void RewardNitro(OffroadRewardEntity *entity, int amount) {
    entity->nitro += amount;
    if (entity->nitro >= 100) entity->nitro = 99;
}
