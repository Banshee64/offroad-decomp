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
} OffroadViManager;

extern OffroadViManager *D_80085E14;
extern u32 func_80061D00(void);
extern void func_80061D20(u32 mask);

/* Install a VI mode and request that the manager apply it on the next retrace. */
void func_8005DF00(OffroadViModeCommon *mode) {
    u32 mask = func_80061D00();
    OffroadViManager *manager = D_80085E14;
    manager->mode = mode;
    manager->state = 1;
    manager->control = manager->mode->control;
    func_80061D20(mask);
}
