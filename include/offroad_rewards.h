#ifndef OFFROAD_REWARDS_H
#define OFFROAD_REWARDS_H

#include "offroad_scheduler_matching.h"
#include "offroad_racer.h"
#include "offroad_sound.h"

enum OffroadRewardKind { REWARD_NITRO, REWARD_CASH, REWARD_SUPERNITRO, REWARD_HELMET };

typedef void (*OffroadRewardApply)(Racer *, int);

/* RewardDisplayTask's task (RewardGive fills it): the scheduler item's head,
 * then the banner's reward kind, its timer (120 ticks per kind) and the
 * player slot. */
typedef struct RewardTask {
    /* 0x00 */ OffroadSchedulerItem *next;
    /* 0x04 */ OffroadSchedulerCallback callback;
    /* 0x08 */ OffroadSchedulerCallback entry;
    /* 0x0C */ u32 classMask;
    /* 0x10 */ s32 delay;
    /* 0x14 */ u32 kind; /* OffroadRewardKind shown */
    /* 0x18 */ u32 timer; /* ticks left; RewardGive tops it up to 60 */
    /* 0x1C */ u32 slot; /* player */
} RewardTask;
extern OffroadRewardApply D_80080028[4];
extern const char *D_80080038[4];
extern int D_80102218[][4];
extern signed char D_800959A0[];
extern RewardTask *D_80101F84[];
extern RewardTask *currentSchedulerItem; /* the running task, seen as the reward task */
extern int D_8006DA10, D_8006D0A0, D_800969AC;
extern u32 D_80100130;
extern int D_801033E0;
extern int D_800D5310[];
extern Racer D_80103BF0[];
extern int D_80097168[];
extern int func_8003142C(Racer *);
extern void func_8002FB10(int);
extern void func_80030B00(int, int, int, const char *);

extern void func_80043EBC(void *, int);
extern RewardTask *func_80043E6C(OffroadSchedulerCallback, u32); /* TaskCreateAfter, returning the reward task */
extern void func_800462F8(void);

#endif
