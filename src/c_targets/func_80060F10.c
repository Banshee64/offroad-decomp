#include "offroad_names.h"
typedef struct SemanticDevBlockInfo {
    unsigned int error_status;
    void *dram_address;
    void *c2_address;
    unsigned int sector_size;
    unsigned int c1_error_count;
    unsigned int c1_error_sector[4];
} SemanticDevBlockInfo;
typedef struct SemanticDevTransferInfo {
    unsigned int command_type;
    unsigned short transfer_mode;
    unsigned short block_number;
    int sector_number;
    unsigned int device_address;
    unsigned int bm_control_shadow;
    unsigned int sequence_control_shadow;
    SemanticDevBlockInfo block[2];
} SemanticDevTransferInfo;
typedef struct SemanticDevPiHandle {
    struct SemanticDevPiHandle *next;
    unsigned char type;
    unsigned char latency;
    unsigned char page_size;
    unsigned char release_duration;
    unsigned char pulse;
    unsigned char domain;
    unsigned char padding[2];
    unsigned int base_address;
    unsigned int speed;
    SemanticDevTransferInfo transfer_info;
} SemanticDevPiHandle;
typedef struct SemanticDevMessageHeader {
    unsigned short type;
    unsigned char priority;
    unsigned char status;
    void *return_queue;
} SemanticDevMessageHeader;
typedef struct SemanticDevIoMessage {
    SemanticDevMessageHeader header;
    void *dram_address;
    unsigned int device_address;
    unsigned int size;
    SemanticDevPiHandle *pi_handle;
} SemanticDevIoMessage;
typedef int (*SemanticDevDma)(
    int direction, unsigned int device_address, void *dram_address,
    unsigned int size
);
typedef int (*SemanticDevEdma)(
    SemanticDevPiHandle *handle, int direction, unsigned int device_address,
    void *dram_address, unsigned int size
);
typedef struct SemanticDeviceManager {
    int active;
    void *thread;
    void *command_queue;
    void *event_queue;
    void *access_queue;
    SemanticDevDma dma;
    SemanticDevEdma edma;
} SemanticDeviceManager;
extern int func_800623F0(void *queue, void *message, int flags);
extern void __osResetGlobalIntMask(unsigned int mask);
extern int osEPiRawWriteIo(
    SemanticDevPiHandle *handle, unsigned int address, unsigned int value
);
extern int osEPiRawReadIo(
    SemanticDevPiHandle *handle, unsigned int address, unsigned int *value
);
extern void __osSetGlobalIntMask(unsigned int mask);
extern int osSendMesg(void *queue, void *message, int flags);
extern void osYieldThread(void);
void __osDevMgrMain(void *arguments) {
    SemanticDevIoMessage *message;
    void *event_message;
    void *dummy_message;
    int result;
    SemanticDeviceManager *manager;
    int send_another_message;

    send_another_message = 0;
    message = 0;
    result = 0;
    manager = (SemanticDeviceManager *)arguments;
    while (1) {
        func_800623F0(manager->command_queue, &message, 1);
        if (message->pi_handle != 0 &&
            message->pi_handle->type == 2 &&
            (message->pi_handle->transfer_info.command_type == 0 ||
             message->pi_handle->transfer_info.command_type == 1)) {
            SemanticDevBlockInfo *block_info;
            SemanticDevTransferInfo *transfer_info;
            transfer_info = &message->pi_handle->transfer_info;
            block_info = &transfer_info->block[transfer_info->block_number];
            transfer_info->sector_number = -1;
            if (transfer_info->transfer_mode != 3) {
                block_info->dram_address =
                    (void *)((unsigned int)block_info->dram_address -
                             block_info->sector_size);
            }
            if (transfer_info->transfer_mode == 2 &&
                message->pi_handle->transfer_info.command_type == 0)
                send_another_message = 1;
            else
                send_another_message = 0;
            func_800623F0(manager->access_queue, &dummy_message, 1);
            __osResetGlobalIntMask(0x00100401);
            osEPiRawWriteIo(
                message->pi_handle, 0x05000510,
                transfer_info->bm_control_shadow | 0x80000000
            );
        /* The event wait loop is a goto loop (loop.c does not see it, so the
           PI status address stays inside the error-29 block as in retail). */
        next_event:
                func_800623F0(manager->event_queue, &event_message, 1);
                transfer_info = &message->pi_handle->transfer_info;
                block_info =
                    &transfer_info->block[transfer_info->block_number];
                if (block_info->error_status == 29) {
                    unsigned int status;
                    osEPiRawWriteIo(
                        message->pi_handle, 0x05000510,
                        transfer_info->bm_control_shadow | 0x10000000
                    );
                    osEPiRawWriteIo(
                        message->pi_handle, 0x05000510,
                        transfer_info->bm_control_shadow
                    );
                    osEPiRawReadIo(
                        message->pi_handle, 0x05000508, &status
                    );
                    if (status & 0x02000000) {
                        osEPiRawWriteIo(
                            message->pi_handle, 0x05000510,
                            transfer_info->bm_control_shadow | 0x01000000
                        );
                    }
                    block_info->error_status = 4;
                    *(volatile unsigned long *)((unsigned long)(0x04600010) | 0xA0000000) = (unsigned long)2;
                    __osSetGlobalIntMask(0x00100C01);
                }
                osSendMesg(
                    message->header.return_queue, message, 0
                );
                if (send_another_message == 1 &&
                    message->pi_handle->transfer_info.block[0].error_status == 0) {
                    send_another_message = 0;
                    goto next_event;
                }
            osSendMesg(manager->access_queue, 0, 0);
            if (message->pi_handle->transfer_info.block_number == 1)
                osYieldThread();
        } else {
            switch (message->header.type) {
            case 11:
                func_800623F0(manager->access_queue, &dummy_message, 1);
                result = manager->dma(
                    0, message->device_address, message->dram_address,
                    message->size
                );
                break;
            case 12:
                func_800623F0(manager->access_queue, &dummy_message, 1);
                result = manager->dma(
                    1, message->device_address, message->dram_address,
                    message->size
                );
                break;
            case 15:
                func_800623F0(manager->access_queue, &dummy_message, 1);
                result = manager->edma(
                    message->pi_handle, 0, message->device_address,
                    message->dram_address, message->size
                );
                break;
            case 16:
                func_800623F0(manager->access_queue, &dummy_message, 1);
                result = manager->edma(
                    message->pi_handle, 1, message->device_address,
                    message->dram_address, message->size
                );
                break;
            case 10:
                osSendMesg(message->header.return_queue, message, 0);
                result = -1;
                break;
            default:
                result = -1;
                break;
            }
            if (result == 0) {
                func_800623F0(manager->event_queue, &event_message, 1);
                osSendMesg(
                    message->header.return_queue, message, 0
                );
                osSendMesg(manager->access_queue, 0, 0);
            }
        }
    }
}
