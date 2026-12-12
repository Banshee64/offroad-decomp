#include "offroad_names.h"
typedef struct SemanticPiHandle {
    struct SemanticPiHandle *next;
    unsigned char type;
    unsigned char latency;
    unsigned char page_size;
    unsigned char release_duration;
    unsigned char pulse;
    unsigned char domain;
    unsigned char pad0A[2];
    unsigned int base_address;
    unsigned int speed;
    unsigned char transfer_info[0x60];
} SemanticPiHandle;
extern SemanticPiHandle *__osCurrentHandle[2];
extern unsigned int func_80062D10(void *address);
int osEPiRawStartDma(
    SemanticPiHandle *handle, int direction, unsigned int device_address,
    void *dram_address, unsigned int size
) {
    unsigned int status;
    unsigned int domain;
    SemanticPiHandle *current_handle;
    status = *(volatile unsigned int *)0xA4600010;
    while (status & 3)
        status = *(volatile unsigned int *)0xA4600010;
    domain = handle->domain;
    if (__osCurrentHandle[domain] != handle) {
        current_handle = __osCurrentHandle[domain];
        if (domain == 0) {
            if (current_handle->latency != handle->latency)
                *(volatile unsigned int *)0xA4600014 = handle->latency;
            if (current_handle->page_size != handle->page_size)
                *(volatile unsigned int *)0xA460001C = handle->page_size;
            if (current_handle->release_duration != handle->release_duration)
                *(volatile unsigned int *)0xA4600020 = handle->release_duration;
            if (current_handle->pulse != handle->pulse)
                *(volatile unsigned int *)0xA4600018 = handle->pulse;
        } else {
            if (current_handle->latency != handle->latency)
                *(volatile unsigned int *)0xA4600024 = handle->latency;
            if (current_handle->page_size != handle->page_size)
                *(volatile unsigned int *)0xA460002C = handle->page_size;
            if (current_handle->release_duration != handle->release_duration)
                *(volatile unsigned int *)0xA4600030 = handle->release_duration;
            if (current_handle->pulse != handle->pulse)
                *(volatile unsigned int *)0xA4600028 = handle->pulse;
        }
        __osCurrentHandle[domain] = handle;
    }
    *(volatile unsigned int *)0xA4600000 = func_80062D10(dram_address);
    *(volatile unsigned int *)0xA4600004 =
        (handle->base_address | device_address) & 0x1FFFFFFF;
    switch (direction) {
    case 0:
        *(volatile unsigned int *)0xA460000C = size - 1;
        break;
    case 1:
        *(volatile unsigned int *)0xA4600008 = size - 1;
        break;
    default:
        return -1;
    }
    return 0;
}
