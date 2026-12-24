/* libultra: osEPiRawStartDma. One retail object (epirawdma.o in the SDK archive). */
/* module: 0x80060B80 0x80060D50 */
#include "offroad_names.h"
#include "offroad_os.h"
#include "offroad_audio.h"

extern OSPiHandle *__osCurrentHandle[2];
/* osEPiRawStartDma: wait for the PI, load the handle's domain timings if
 * they changed, then start a DMA in the given direction. */
int osEPiRawStartDma(
    OSPiHandle *handle, int direction, unsigned int device_address,
    void *dram_address, unsigned int size
) {
    unsigned int status;
    unsigned int domain;
    OSPiHandle *current_handle;
    status = *(volatile unsigned int *)0xA4600010;
    while (status & 3)
        status = *(volatile unsigned int *)0xA4600010;
    domain = handle->domain;
    if (__osCurrentHandle[domain] != handle) {
        current_handle = __osCurrentHandle[domain];
        if (domain == 0) {
            if (current_handle->latency != handle->latency)
                *(volatile unsigned int *)0xA4600014 = handle->latency;
            if (current_handle->pageSize != handle->pageSize)
                *(volatile unsigned int *)0xA460001C = handle->pageSize;
            if (current_handle->relDuration != handle->relDuration)
                *(volatile unsigned int *)0xA4600020 = handle->relDuration;
            if (current_handle->pulse != handle->pulse)
                *(volatile unsigned int *)0xA4600018 = handle->pulse;
        } else {
            if (current_handle->latency != handle->latency)
                *(volatile unsigned int *)0xA4600024 = handle->latency;
            if (current_handle->pageSize != handle->pageSize)
                *(volatile unsigned int *)0xA460002C = handle->pageSize;
            if (current_handle->relDuration != handle->relDuration)
                *(volatile unsigned int *)0xA4600030 = handle->relDuration;
            if (current_handle->pulse != handle->pulse)
                *(volatile unsigned int *)0xA4600028 = handle->pulse;
        }
        __osCurrentHandle[domain] = handle;
    }
    *(volatile unsigned int *)0xA4600000 = osVirtualToPhysical(dram_address);
    *(volatile unsigned int *)0xA4600004 =
        (handle->baseAddress | device_address) & 0x1FFFFFFF;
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
