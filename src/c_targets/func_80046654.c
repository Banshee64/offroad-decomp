/* kmc-flags: -g */
#include "offroad_rewards.h"

void RewardCash(Racer *entity, int amount) {
    int slot = RacerPlayerIndex(entity);
    if (entity == &gRacers[gPlayerRacers[slot]])
        gPlayerCash[slot] += amount;
}
