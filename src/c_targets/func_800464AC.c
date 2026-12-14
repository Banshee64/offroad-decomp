/* kmc-flags: -g */
#include "offroad_rewards.h"

/* Give a racer amount of reward kind (cash counts four times) through
   gRewardFuncs. For a player also play sound 0x43B, add to the shown total and
   start the RewardDisplayTask banner, or extend a running one for the same kind. */
void RewardGive(Racer *entity, int kind, int amount) {
    int slot;
    OffroadSchedulerItem *task;
    if (kind == REWARD_CASH) amount *= 4;
    gRewardFuncs[kind](entity, amount);
    if (entity->flags & 2) {
        slot = RacerPlayerIndex(entity);
        SoundPlayScaledForPlayer(0x43B, 255, 1.0f, slot);
        gRewardShown[slot][kind] += amount;
        if (!gRewardShowing[slot]) {
            task = TaskCreateAfter(RewardDisplayTask, 0x2800);
            if (task != 0) {
                task->unk18 = 120;
                task->unk14 = kind;
                task->unk1C = slot;
                gRewardShowing[slot] = 1;
                gRewardTask[slot] = task;
            }
        } else {
            task = gRewardTask[slot];
            if (task != 0 && kind == task->unk14 && (int)task->unk18 < 60)
                task->unk18 = 60;
        }
    }
}
