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
extern u32 __osDisableInt(void);
extern void __osRestoreInt(u32 mask);

/* Install a VI mode and request that the manager apply it on the next retrace. */
void osViSetMode(OffroadViModeCommon *mode) {
    u32 mask = __osDisableInt();
    OffroadViManager *manager = D_80085E14;
    manager->mode = mode;
    manager->state = 1;
    manager->control = manager->mode->control;
    __osRestoreInt(mask);
}
