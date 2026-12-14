#include "offroad_rewards.h"

/* Nitro reward: add amount nitros, capped at 99. */
void RewardNitro(Racer *entity, int amount) {
    entity->nitroCount += amount;
    if (entity->nitroCount >= 100) entity->nitroCount = 99;
}
