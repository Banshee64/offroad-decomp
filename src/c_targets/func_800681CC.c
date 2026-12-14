#include "offroad_names.h"
#include "offroad_os.h"
/* OFFROAD_TRAILING_ZERO_PADDING */
extern OSPifRam __osPfsPifRam;
extern unsigned char D_80102110; /* __osContLastCmd */
extern unsigned char D_800970E4; /* __osMaxControllers */
/*
 * __osPfsRequestData: fills __osPfsPifRam with `command` (status request) for every
 * controller and records it as __osContLastCmd.
 */
void __osPfsRequestData(unsigned char command) {
    unsigned char *ptr;
    unsigned int *pifStatus;
    __OSContRequesFormat packet;
    int i;
    D_80102110 = command;
    for (i = 15; i >= 0; i--) ((unsigned int *)&__osPfsPifRam)[i] = 0;
    pifStatus = &__osPfsPifRam.pifstatus;
    ptr = (unsigned char *)pifStatus - 60;
    *pifStatus = 1;
    packet.dummy = 0xff;
    packet.txsize = 1;
    packet.rxsize = 3;
    packet.cmd = command;
    packet.typeh = 0xff;
    packet.typel = 0xff;
    packet.status = 0xff;
    packet.dummy1 = 0xff;
    for (i = 0; i < D_800970E4; i++) {
        *(__OSContRequesFormat *)ptr = packet;
        ptr += sizeof(__OSContRequesFormat);
    }
    *ptr = 0xfe;
}
