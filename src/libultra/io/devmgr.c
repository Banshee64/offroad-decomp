/* libultra: __osDevMgrMain. One retail object (devmgr.o in the SDK archive). */
/* module: 0x80060F10 0x800612D0 */
/* kmc-rodata: 0x80087C80 */
#include "offroad_names.h"
#include "offroad_os.h"
#include "offroad_audio.h"

extern void __osResetGlobalIntMask(unsigned int mask);
extern int osEPiRawWriteIo(
    OSPiHandle *handle, unsigned int address, unsigned int value
);
extern int osEPiRawReadIo(
    OSPiHandle *handle, unsigned int address, unsigned int *value
);
extern void __osSetGlobalIntMask(unsigned int mask);
extern void osYieldThread(void);
/* __osDevMgrMain: PI device manager thread: runs queued DMA requests
 * (with the 64DD block-transfer path) and replies to each. */
void __osDevMgrMain(void *arguments) {
    OSIoMesg *message;
    void *event_message;
    void *dummy_message;
    int result;
    OSDevMgr *manager;
    int send_another_message;

    send_another_message = 0;
    message = 0;
    result = 0;
    manager = (OSDevMgr *)arguments;
    while (1) {
        osRecvMesg(manager->cmdQueue, &message, 1);
        if (message->piHandle != 0 &&
            message->piHandle->type == 2 &&
            (message->piHandle->transferInfo.cmdType == 0 ||
             message->piHandle->transferInfo.cmdType == 1)) {
            __OSBlockInfo *block_info;
            __OSTranxInfo *transfer_info;
            transfer_info = &message->piHandle->transferInfo;
            block_info = &transfer_info->block[transfer_info->blockNum];
            transfer_info->sectorNum = -1;
            if (transfer_info->transferMode != 3) {
                block_info->dramAddr =
                    (void *)((unsigned int)block_info->dramAddr -
                             block_info->sectorSize);
            }
            if (transfer_info->transferMode == 2 &&
                message->piHandle->transferInfo.cmdType == 0)
                send_another_message = 1;
            else
                send_another_message = 0;
            osRecvMesg(manager->acsQueue, &dummy_message, 1);
            __osResetGlobalIntMask(0x00100401);
            osEPiRawWriteIo(
                message->piHandle, 0x05000510,
                transfer_info->bmCtlShadow | 0x80000000
            );
        /* The event wait loop is a goto loop (loop.c does not see it, so the
           PI status address stays inside the error-29 block as in retail). */
        next_event:
                osRecvMesg(manager->evtQueue, &event_message, 1);
                transfer_info = &message->piHandle->transferInfo;
                block_info =
                    &transfer_info->block[transfer_info->blockNum];
                if (block_info->errStatus == 29) {
                    unsigned int status;
                    osEPiRawWriteIo(
                        message->piHandle, 0x05000510,
                        transfer_info->bmCtlShadow | 0x10000000
                    );
                    osEPiRawWriteIo(
                        message->piHandle, 0x05000510,
                        transfer_info->bmCtlShadow
                    );
                    osEPiRawReadIo(
                        message->piHandle, 0x05000508, &status
                    );
                    if (status & 0x02000000) {
                        osEPiRawWriteIo(
                            message->piHandle, 0x05000510,
                            transfer_info->bmCtlShadow | 0x01000000
                        );
                    }
                    block_info->errStatus = 4;
                    *(volatile unsigned long *)((unsigned long)(0x04600010) | 0xA0000000) = (unsigned long)2;
                    __osSetGlobalIntMask(0x00100C01);
                }
                osSendMesg(
                    message->hdr.retQueue, message, 0
                );
                if (send_another_message == 1 &&
                    message->piHandle->transferInfo.block[0].errStatus == 0) {
                    send_another_message = 0;
                    goto next_event;
                }
            osSendMesg(manager->acsQueue, 0, 0);
            if (message->piHandle->transferInfo.blockNum == 1)
                osYieldThread();
        } else {
            switch (message->hdr.type) {
            case 11:
                osRecvMesg(manager->acsQueue, &dummy_message, 1);
                result = manager->dma(
                    0, message->devAddr, message->dramAddr,
                    message->size
                );
                break;
            case 12:
                osRecvMesg(manager->acsQueue, &dummy_message, 1);
                result = manager->dma(
                    1, message->devAddr, message->dramAddr,
                    message->size
                );
                break;
            case 15:
                osRecvMesg(manager->acsQueue, &dummy_message, 1);
                result = manager->edma(
                    message->piHandle, 0, message->devAddr,
                    message->dramAddr, message->size
                );
                break;
            case 16:
                osRecvMesg(manager->acsQueue, &dummy_message, 1);
                result = manager->edma(
                    message->piHandle, 1, message->devAddr,
                    message->dramAddr, message->size
                );
                break;
            case 10:
                osSendMesg(message->hdr.retQueue, message, 0);
                result = -1;
                break;
            default:
                result = -1;
                break;
            }
            if (result == 0) {
                osRecvMesg(manager->evtQueue, &event_message, 1);
                osSendMesg(
                    message->hdr.retQueue, message, 0
                );
                osSendMesg(manager->acsQueue, 0, 0);
            }
        }
    }
}
