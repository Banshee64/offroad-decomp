#include "offroad_rewards.h"

void RewardSuperNitro(Racer *entity, int amount) {
    entity->nitroCount += amount;
    if (entity->nitroCount >= 100) entity->nitroCount = 99;
    entity->flags |= 0x01000000;
}
