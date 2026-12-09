#include "offroad_rewards.h"

void RewardNitro(Racer *entity, int amount) {
    entity->nitroCount += amount;
    if (entity->nitroCount >= 100) entity->nitroCount = 99;
}
