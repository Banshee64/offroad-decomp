/* kmc-flags: -g */
#include "offroad_rewards.h"

/* Cash reward: add amount to the player's cash if entity is that player's racer. */
void RewardCash(Racer *entity, int amount) {
    int slot = RacerPlayerIndex(entity);
    if (entity == &gRacers[gPlayerRacers[slot]])
        gPlayerCash[slot] += amount;
}
