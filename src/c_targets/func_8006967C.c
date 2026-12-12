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
extern u32 __OSGlobalIntMask;
extern void __osLeoResume(void);

#define OFFROAD_PI_STATUS (*(volatile u32 *)0xA4600010)
#define OFFROAD_LEO_BM_CONTROL (*(volatile u32 *)0xA5000510)

/* __osLeoAbnormalResume: reset the buffer manager, then re-enable PI events. */
void __osLeoAbnormalResume(void)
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
    __osLeoResume();
    OFFROAD_PI_STATUS = 2;
    __OSGlobalIntMask |= 0x00100401;
}
