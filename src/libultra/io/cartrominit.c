/* libultra: osCartRomInit. One retail object (cartrominit.o in the SDK archive). */
/* module: 0x80060D50 0x80060E20 */
#include "offroad_names.h"
#include "offroad_os.h"

extern OSPiHandle CartRomHandle;
extern OSPiHandle *__osPiTable;
extern int osPiRawReadIo(unsigned int address, unsigned int *value);
extern void bzero(void *address, int size);
extern unsigned int __osDisableInt(void);
extern void __osRestoreInt(unsigned int mask);
/* osCartRomInit: build the cartridge ROM PI handle from the ROM header's
 * timing word and add it to the PI handle table (once). */
OSPiHandle *osCartRomInit(void) {
    unsigned int domain = 0;
    unsigned int saved_mask;
    if (CartRomHandle.baseAddress == 0xB0000000) return &CartRomHandle;
    CartRomHandle.type = 0;
    CartRomHandle.baseAddress = 0xB0000000;
    osPiRawReadIo(0, &domain);
    CartRomHandle.latency = domain & 0xFF;
    CartRomHandle.pulse = (domain >> 8) & 0xFF;
    CartRomHandle.pageSize = (domain >> 16) & 0xF;
    CartRomHandle.relDuration = (domain >> 20) & 0xF;
    CartRomHandle.domain = 0;
    bzero(&CartRomHandle.transferInfo, 0x60);
    saved_mask = __osDisableInt();
    CartRomHandle.next = __osPiTable;
    __osPiTable = &CartRomHandle;
    __osRestoreInt(saved_mask);
    return &CartRomHandle;
}
