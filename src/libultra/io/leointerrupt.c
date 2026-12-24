/* libultra: __osLeoInterrupt, __osLeoAbnormalResume, __osLeoResume. One retail object (leointerrupt.o in the SDK archive). */
/* module: 0x80069170 0x80069800 */
#include "offroad_types.h"
#include "offroad_os.h"
#include "offroad_scheduler_matching.h"

extern OSPiHandle *__osDiskHandle;
extern u32 __OSGlobalIntMask;
extern s32 osEPiRawStartDma(OSPiHandle *, s32, u32, void *, u32); /* __osEPiRawStartDma */
extern void __osLeoAbnormalResume(void);
extern void __osLeoResume(void);

#define OFFROAD_PI_STATUS (*(volatile u32 *)0xA4600010)
#define OFFROAD_LEO_STATUS (*(volatile u32 *)0xA5000508)
#define OFFROAD_LEO_BM_CTL (*(volatile u32 *)0xA5000510)
#define OFFROAD_LEO_BM_STATUS (*(volatile u32 *)0xA5000510)

#define WAIT_ON_IOBUSY(stat)                \
    stat = OFFROAD_PI_STATUS;               \
    while (stat & 3)                        \
        stat = OFFROAD_PI_STATUS

/* __osLeoInterrupt: 64DD PI interrupt service for the disk transfer state
   machine (libultra 2.0I leointerrupt.c). */
s32 __osLeoInterrupt(void)
{
    u32 stat;
    volatile u32 pi_stat;
    u32 bm_stat;
    __OSTranxInfo *info;
    __OSBlockInfo *blockInfo;

    info = &__osDiskHandle->transferInfo;
    blockInfo = &info->block[info->blockNum];
    pi_stat = OFFROAD_PI_STATUS;
    if (pi_stat & 1) {
        __OSGlobalIntMask = __OSGlobalIntMask & ~0x800;
        blockInfo->errStatus = 29;
        __osLeoResume();
        return 1;
    }
    WAIT_ON_IOBUSY(pi_stat);
    stat = OFFROAD_LEO_STATUS;
    if (stat & 0x02000000) {
        WAIT_ON_IOBUSY(pi_stat);
        OFFROAD_LEO_BM_CTL = info->bmCtlShadow | 0x01000000;
        blockInfo->errStatus = 0;
        return 0;
    }
    if (info->cmdType == 2) {
        return 1;
    }
    if (stat & 0x08000000) {
        WAIT_ON_IOBUSY(pi_stat);
        stat = OFFROAD_LEO_STATUS;
        blockInfo->errStatus = 22;
        __osLeoResume();
        OFFROAD_PI_STATUS = 2;
        __OSGlobalIntMask |= 0x100401;
        return 1;
    }
    if (info->cmdType == 1) {
        if ((stat & 0x40000000) == 0) {
            if (info->sectorNum + 1 != info->transferMode * 85) {
                blockInfo->errStatus = 24;
                __osLeoAbnormalResume();
                return 1;
            }
            OFFROAD_PI_STATUS = 2;
            __OSGlobalIntMask |= 0x100401;
            blockInfo->errStatus = 0;
            __osLeoResume();
            return 1;
        }
        blockInfo->dramAddr = (void *)((u32)blockInfo->dramAddr + blockInfo->sectorSize);
        info->sectorNum++;
        osEPiRawStartDma(__osDiskHandle, 1, 0x05000400, blockInfo->dramAddr, blockInfo->sectorSize);
        return 1;
    }
    if (info->cmdType == 0) {
        if (info->transferMode == 3) {
            if ((s32)blockInfo->C1ErrNum + 17 < info->sectorNum) {
                blockInfo->errStatus = 0;
                __osLeoAbnormalResume();
                return 1;
            }
            if ((stat & 0x40000000) == 0) {
                blockInfo->errStatus = 23;
                __osLeoAbnormalResume();
                return 1;
            }
        } else {
            blockInfo->dramAddr = (void *)((u32)blockInfo->dramAddr + blockInfo->sectorSize);
        }
        bm_stat = OFFROAD_LEO_BM_STATUS;
        if (((bm_stat & 0x00400000) && (bm_stat & 0x00200000)) || (bm_stat & 0x02000000)) {
            if (blockInfo->C1ErrNum > 3) {
                if (info->transferMode != 3 || info->sectorNum > 82) {
                    blockInfo->errStatus = 23;
                    __osLeoAbnormalResume();
                    return 1;
                }
            } else {
                int errNum = blockInfo->C1ErrNum;

                blockInfo->C1ErrSector[errNum] = info->sectorNum + 1;
            }
            blockInfo->C1ErrNum++;
        }
        if (stat & 0x10000000) {
            if (info->sectorNum + 1 != 88) {
                blockInfo->errStatus = 24;
                __osLeoAbnormalResume();
            }
            if (info->transferMode == 2 && info->blockNum == 0) {
                info->blockNum = 1;
                info->sectorNum = -1;
                info->block[1].dramAddr = (void *)((u32)info->block[1].dramAddr - info->block[1].sectorSize);
                blockInfo->errStatus = 22;
            } else {
                OFFROAD_PI_STATUS = 2;
                __OSGlobalIntMask |= 0x100401;
                info->cmdType = 2;
                blockInfo->errStatus = 0;
            }
            osEPiRawStartDma(__osDiskHandle, 0, 0x05000000, blockInfo->C2Addr, blockInfo->sectorSize * 4);
            return 1;
        }
        if (info->sectorNum == -1 && info->transferMode == 2 && info->blockNum == 1) {
            __OSBlockInfo *bptr = &info->block[0];

            if (bptr->C1ErrNum == 0) {
                if (((u32 *)bptr->C2Addr)[0] | ((u32 *)bptr->C2Addr)[1] | ((u32 *)bptr->C2Addr)[2] |
                    ((u32 *)bptr->C2Addr)[3]) {
                    bptr->errStatus = 24;
                    __osLeoAbnormalResume();
                    return 1;
                }
            }
            bptr->errStatus = 0;
            __osLeoResume();
        }
        info->sectorNum++;
        if (stat & 0x40000000) {
            if (info->sectorNum > 84) {
                blockInfo->errStatus = 24;
                __osLeoAbnormalResume();
                return 1;
            }
            osEPiRawStartDma(__osDiskHandle, 0, 0x05000400, blockInfo->dramAddr, blockInfo->sectorSize);
            blockInfo->errStatus = 0;
            return 1;
        }
        if (info->sectorNum <= 84) {
            blockInfo->errStatus = 24;
            __osLeoAbnormalResume();
            return 1;
        }
        return 1;
    }
    blockInfo->errStatus = 4;
    __osLeoAbnormalResume();
    return 1;
}

#define OFFROAD_PI_STATUS (*(volatile u32 *)0xA4600010)
#define OFFROAD_LEO_BM_CONTROL (*(volatile u32 *)0xA5000510)

/* __osLeoAbnormalResume: reset the buffer manager, then re-enable PI events. */
void __osLeoAbnormalResume(void)
{
    __OSTranxInfo *info;
    u32 piStatus;

    info = &__osDiskHandle->transferInfo;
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

extern __OSEventState __osEventStateTab[]; /* __osEventStateTab */
extern OSThread *__osRunQueue; /* __osRunQueue */
extern void __osEnqueueThread(OSThread **queue, OSThread *thread);

/* __osLeoResume: post the PI event and wake one waiting message receiver. */
void __osLeoResume(void)
{
    __OSEventState *event;
    OSMesgQueue *queue;
    s32 slot;

    event = &__osEventStateTab[8];
    queue = event->messageQueue;
    if (queue == 0 || queue->validCount >= queue->msgCount)
        return;
    slot = (queue->first + queue->validCount) % queue->msgCount;
    queue->msg[slot] = event->message;
    queue->validCount++;
    if (queue->mtqueue->next != 0)
        __osEnqueueThread(&__osRunQueue, __osPopThread(&queue->mtqueue));
}
