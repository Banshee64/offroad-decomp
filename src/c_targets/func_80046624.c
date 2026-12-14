#include "offroad_rewards.h"

/* Super nitro reward: add amount nitros (capped at 99) and set racer flag 0x01000000. */
void RewardSuperNitro(Racer *entity, int amount) {
    entity->nitroCount += amount;
    if (entity->nitroCount >= 100) entity->nitroCount = 99;
    entity->flags |= 0x01000000;
}
