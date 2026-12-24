/* libultra: osPiRawStartDma. One retail object (pirawdma.o in the SDK archive). */
/* module: 0x800683F0 0x800684C0 */
#include "offroad_names.h"
#include "offroad_audio.h"
#include "offroad_os.h"

/*
 * osPiRawStartDma: waits for the PI, then starts a DMA of size bytes between cartridge
 * address devAddr (relative to osRomBase) and dramAddr; direction 0 reads the
 * cartridge, 1 writes it, anything else returns -1.
 */
int osPiRawStartDma(int direction, unsigned int devAddr,
                  void *dramAddr, unsigned int size) {
    unsigned int status;
    while ((status = *(volatile unsigned int *)0xA4600010) & 3) {}
    *(volatile unsigned int *)0xA4600000 = osVirtualToPhysical(dramAddr);
    *(volatile unsigned int *)0xA4600004 =
        (*(unsigned int *)0x80000308 | devAddr) & 0x1fffffff;
    switch (direction) {
    case 0:
        *(volatile unsigned int *)0xA460000c = size - 1;
        break;
    case 1:
        *(volatile unsigned int *)0xA4600008 = size - 1;
        break;
    default:
        return -1;
    }
    return 0;
}
