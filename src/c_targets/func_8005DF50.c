#include "offroad_scheduler_matching.h"

typedef struct {
    u32 reserved;
    u32 control;
} OffroadViModeCommon;

typedef struct {
    u16 state;
    u8 reserved_before_mode[6];
    OffroadViModeCommon *mode;
    u32 control;
} OffroadViContext;

extern OffroadViContext *D_80085E14;
extern u32 func_80061D00(void);
extern void func_80061D20(u32 mask);

/* Apply requested VI control-register features and mark the context changed. */
void osViSetSpecialFeatures(u32 features) {
    u32 mask = func_80061D00();

    if (features & 0x01) D_80085E14->control |= 0x08;
    if (features & 0x02) D_80085E14->control &= ~0x08;
    if (features & 0x04) D_80085E14->control |= 0x04;
    if (features & 0x08) D_80085E14->control &= ~0x04;
    if (features & 0x10) D_80085E14->control |= 0x10;
    if (features & 0x20) D_80085E14->control &= ~0x10;
    if (features & 0x40) {
        D_80085E14->control |= 0x10000;
        D_80085E14->control &= ~0x300;
    }
    if (features & 0x80) {
        D_80085E14->control &= ~0x10000;
        D_80085E14->control |= D_80085E14->mode->control & 0x300;
    }
    D_80085E14->state |= 0x08;
    func_80061D20(mask);
}
