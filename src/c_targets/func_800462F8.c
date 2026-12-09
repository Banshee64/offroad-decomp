/* kmc-flags: -g */
#include "offroad_rewards.h"

void RewardDisplayTask(void) {
    int kind = currentSchedulerItem->unk14;
    int slot = currentSchedulerItem->unk1C;
    int y;
    int mode = gNumPlayers;
    OffroadSchedulerItem *task;
    if (mode == 1 || gViewIndex != slot) {
        y = 262;
        if (mode == 1) y = 352;
        TextSetFont(1);
        gTextPalette = 32;
        gTextFlags |= 4;
        TextDrawIntSuffix(256, y, gRewardShown[slot][kind], gRewardNames[kind]);
        TextSetFont(0);
    }
    task = currentSchedulerItem;
    task->unk18 -= gFrameTicks;
    if ((int)task->unk18 < 0) {
        gRewardShown[slot][kind] = 0;
        do {
            kind++;
            if (kind >= 4) kind = 0;
        } while (kind != task->unk14 && gRewardShown[slot][kind] == 0);
        if (gRewardShown[slot][kind] == 0) {
            gRewardShowing[slot] = 0;
            gRewardTask[slot] = 0;
            TaskSetNext(currentSchedulerItem->callback, -1);
            goto done;
        }
        task->unk14 = kind;
        task->unk18 += 120;
    }
    TaskSetNext(currentSchedulerItem->callback, 1);
done:
}
