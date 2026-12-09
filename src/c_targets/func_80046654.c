/* kmc-flags: -g */
#include "offroad_rewards.h"

void RewardCash(OffroadRewardEntity *entity, int amount) {
    int slot = RacerPlayerIndex(entity);
    if (entity == &gRacers[gPlayerRacers[slot]])
        gPlayerCash[slot] += amount;
}
