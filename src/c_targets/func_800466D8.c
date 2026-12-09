/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_rewards.h"

void RewardHelmet(Racer *entity, int amount) {
    entity->helmetValue += amount * 1200;
}
