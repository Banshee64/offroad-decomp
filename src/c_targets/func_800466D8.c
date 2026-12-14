/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_rewards.h"

/* Helmet reward: add amount * 1200 to the racer's helmet value. */
void RewardHelmet(Racer *entity, int amount) {
    entity->helmetValue += amount * 1200;
}
