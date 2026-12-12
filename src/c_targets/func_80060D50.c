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
extern SemanticPiHandle CartRomHandle;
extern SemanticPiHandle *__osPiTable;
extern int osPiRawReadIo(unsigned int address, unsigned int *value);
extern void bzero(void *address, int size);
extern unsigned int __osDisableInt(void);
extern void __osRestoreInt(unsigned int mask);
SemanticPiHandle *osCartRomInit(void) {
    unsigned int domain = 0;
    unsigned int saved_mask;
    if (CartRomHandle.base_address == 0xB0000000) return &CartRomHandle;
    CartRomHandle.type = 0;
    CartRomHandle.base_address = 0xB0000000;
    osPiRawReadIo(0, &domain);
    CartRomHandle.latency = domain & 0xFF;
    CartRomHandle.pulse = (domain >> 8) & 0xFF;
    CartRomHandle.page_size = (domain >> 16) & 0xF;
    CartRomHandle.release_duration = (domain >> 20) & 0xF;
    CartRomHandle.domain = 0;
    bzero(&CartRomHandle.transfer_info, 0x60);
    saved_mask = __osDisableInt();
    CartRomHandle.next = __osPiTable;
    __osPiTable = &CartRomHandle;
    __osRestoreInt(saved_mask);
    return &CartRomHandle;
}
