/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_race.h"
/* Arcade operator setting by id (ArcadeSettingId); only four are kept, else 0. */
s32 ArcadeValueGet(s32 selector)
{
    u32 result;
    switch (selector) {
    case ARCADE_DIFFICULTY: result = gArcadeDifficulty; break;
    case ARCADE_CONTINUE_CASH: result = gArcadeContinueCash; break;
    case ARCADE_START_BONUS_TIME: result = gArcadeStartBonusTime; break;
    case ARCADE_CHECKPOINT_BONUS_TIME: result = gArcadeCheckpointBonusTime; break;
    default: result = 0; break;
    }
    return result;
}
