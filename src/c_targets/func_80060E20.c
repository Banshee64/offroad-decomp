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
extern SemanticPiHandle LeoDiskHandle;
extern SemanticPiHandle *__osPiTable;
extern SemanticPiHandle *__osDiskHandle;
extern void bzero(void *address, int size);
extern unsigned int __osDisableInt(void);
extern void __osRestoreInt(unsigned int mask);
SemanticPiHandle *osLeoDiskInit(void) {
    unsigned int saved_mask;
    LeoDiskHandle.type = 2;
    LeoDiskHandle.base_address = 0xA5000000;
    LeoDiskHandle.latency = 3;
    LeoDiskHandle.pulse = 6;
    LeoDiskHandle.page_size = 6;
    LeoDiskHandle.release_duration = 2;
    LeoDiskHandle.domain = 1;
    *(volatile unsigned int *)0xA4600024 = LeoDiskHandle.latency;
    *(volatile unsigned int *)0xA4600028 = LeoDiskHandle.pulse;
    *(volatile unsigned int *)0xA460002C = LeoDiskHandle.page_size;
    *(volatile unsigned int *)0xA4600030 = LeoDiskHandle.release_duration;
    bzero(&LeoDiskHandle.transfer_info, 0x60);
    saved_mask = __osDisableInt();
    LeoDiskHandle.next = __osPiTable;
    __osPiTable = &LeoDiskHandle;
    __osDiskHandle = &LeoDiskHandle;
    __osRestoreInt(saved_mask);
    return &LeoDiskHandle;
}
