#include "offroad_types.h"

typedef struct {
    u8 pad00[16];
    u32 buffer_manager_control;
} OffroadLeoTransferInfo;

typedef struct {
    u8 pad00[20];
    OffroadLeoTransferInfo transfer_info;
} OffroadLeoHandle;

extern OffroadLeoHandle *D_800963C4;
extern u32 D_80085AC0;
extern void func_8006974C(void);

#define OFFROAD_PI_STATUS (*(volatile u32 *)0xA4600010)
#define OFFROAD_LEO_BM_CONTROL (*(volatile u32 *)0xA5000510)

/* __osLeoAbnormalResume: reset the buffer manager, then re-enable PI events. */
void func_8006967C(void)
{
    OffroadLeoTransferInfo *info;
    u32 pi_status;

    info = &D_800963C4->transfer_info;
    pi_status = OFFROAD_PI_STATUS;
    while (pi_status & 3)
        pi_status = OFFROAD_PI_STATUS;
    OFFROAD_LEO_BM_CONTROL = info->buffer_manager_control | 0x10000000;
    pi_status = OFFROAD_PI_STATUS;
    while (pi_status & 3)
        pi_status = OFFROAD_PI_STATUS;
    OFFROAD_LEO_BM_CONTROL = info->buffer_manager_control;
    func_8006974C();
    OFFROAD_PI_STATUS = 2;
    D_80085AC0 |= 0x00100401;
}
