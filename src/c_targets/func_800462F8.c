/* kmc-flags: -g */
#include "offroad_rewards.h"
#include "offroad_race.h"
#include "offroad_draw.h"
#include "offroad_camera.h"

/* Reward banner task: shows player slot's total for reward kind (kind) at
   y 352 (one player) or 262 (two players, drawn only when gViewIndex != slot);
   when the timer runs out it clears that total and moves to the next
   kind with a nonzero total, or ends. */
void RewardDisplayTask(void) {
    int kind = ((RewardTask *)currentSchedulerItem)->kind;
    int slot = ((RewardTask *)currentSchedulerItem)->slot;
    int y;
    int numPlayers = gNumPlayers;
    RewardTask *task;
    if (numPlayers == 1 || gViewIndex != slot) {
        y = 262;
        if (numPlayers == 1) y = 352;
        TextSetFont(1);
        gTextPalette = 32;
        gTextFlags |= 4;
        TextDrawIntSuffix(256, y, gRewardShown[slot][kind], gRewardNames[kind]);
        TextSetFont(0);
    }
    task = (RewardTask *)currentSchedulerItem;
    task->timer -= gFrameTicks;
    if ((int)task->timer < 0) {
        gRewardShown[slot][kind] = 0;
        do {
            kind++;
            if (kind >= 4) kind = 0;
        } while (kind != task->kind && gRewardShown[slot][kind] == 0);
        if (gRewardShown[slot][kind] == 0) {
            gRewardShowing[slot] = 0;
            gRewardTask[slot] = 0;
            TaskSetNext((u32)currentSchedulerItem->callback, -1);
            return;
        }
        task->kind = kind;
        task->timer += 120;
    }
    TaskSetNext((u32)currentSchedulerItem->callback, 1);
}
