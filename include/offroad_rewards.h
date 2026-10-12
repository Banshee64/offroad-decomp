#ifndef OFFROAD_REWARDS_H
#define OFFROAD_REWARDS_H

#include "offroad_scheduler_matching.h"

enum OffroadRewardKind { REWARD_NITRO, REWARD_CASH, REWARD_SUPERNITRO, REWARD_HELMET };

typedef struct OffroadRewardEntity {
    u32 flags;
    u8 unknown004[0x2BC];
    s32 helmetValue;
    s32 unknown2C4;
    s32 nitro;
    u8 unknown2CC[0x28];
} OffroadRewardEntity;

typedef void (*OffroadRewardApply)(OffroadRewardEntity *, int);
extern OffroadRewardApply D_80080028[4];
extern const char *D_80080038[4];
extern int D_80102218[][4];
extern signed char D_800959A0[];
extern OffroadSchedulerItem *D_80101F84[];
extern OffroadSchedulerItem *currentSchedulerItem;
extern int D_8006DA10, D_8006D0A0, D_800969AC;
extern u32 D_80100130;
extern int D_801033E0;
extern int D_800D5310[];
extern OffroadRewardEntity D_80103BF0[];
extern int D_80097168[];
extern int func_8003142C(OffroadRewardEntity *);
extern void func_8002FB10(int);
extern void func_80030B00(int, int, int, const char *);
extern void func_800475FC(int, int, float, int);
extern void func_80043EBC(void *, int);
extern OffroadSchedulerItem *func_80043E6C(OffroadSchedulerCallback, u32);
extern void func_800462F8(void);

#endif
