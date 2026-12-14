#include "offroad_names.h"
#include "offroad_os.h"
#include "offroad_audio.h"
extern unsigned char __osPfsPifRam[64];
extern unsigned char D_8012C020[4][64];
extern unsigned char D_80102110;
extern void __osSiGetAccess(void);
extern void __osSiRelAccess(void);
extern int __osSiRawStartDma(int direction, void *address);
extern int osRecvMesg(void *queue, void *message, int flags);
/* osMotorStop: send the prebuilt rumble-off write for this channel and
 * check the reply's data CRC. */
int osMotorStop(OSPfs *pfs) {
    int i;
    int result;
    unsigned char *pointer;
    __OSContRamReadFormat response;
    pointer = __osPfsPifRam;
    __osSiGetAccess();
    D_80102110 = 3;
    __osSiRawStartDma(1, D_8012C020[pfs->channel]);
    osRecvMesg(pfs->queue, 0, 1);
    result = __osSiRawStartDma(0, __osPfsPifRam);
    osRecvMesg(pfs->queue, 0, 1);
    pointer = __osPfsPifRam;
    if (pfs->channel != 0) {
        for (i = 0; i < pfs->channel; i++) pointer++;
    }
    response = *(__OSContRamReadFormat *)pointer;
    result = (response.rxsize & 0xc0) >> 4;
    if (result == 0 && response.datacrc != 0) result = 4;
    __osSiRelAccess();
    return result;
}
