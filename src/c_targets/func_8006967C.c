#include "offroad_types.h"
#include "offroad_os.h"

extern OSPiHandle *D_800963C4; /* __osDiskHandle */
extern u32 __OSGlobalIntMask;
extern void __osLeoResume(void);

#define OFFROAD_PI_STATUS (*(volatile u32 *)0xA4600010)
#define OFFROAD_LEO_BM_CONTROL (*(volatile u32 *)0xA5000510)

/* __osLeoAbnormalResume: reset the buffer manager, then re-enable PI events. */
void __osLeoAbnormalResume(void)
{
    __OSTranxInfo *info;
    u32 piStatus;

    info = &D_800963C4->transferInfo;
    piStatus = OFFROAD_PI_STATUS;
    while (piStatus & 3)
        piStatus = OFFROAD_PI_STATUS;
    OFFROAD_LEO_BM_CONTROL = info->bmCtlShadow | 0x10000000;
    piStatus = OFFROAD_PI_STATUS;
    while (piStatus & 3)
        piStatus = OFFROAD_PI_STATUS;
    OFFROAD_LEO_BM_CONTROL = info->bmCtlShadow;
    __osLeoResume();
    OFFROAD_PI_STATUS = 2;
    __OSGlobalIntMask |= 0x00100401;
}
