#include "offroad_names.h"
#include "offroad_os.h"
extern OSPifRam __osPfsPifRam;
extern unsigned char D_800970E4; /* __osMaxControllers */
/*
 * __osPfsGetInitData: reads each controller's status reply from __osPfsPifRam into
 * data[] and sets bit n of *pattern for each controller that answered.
 */
void __osPfsGetInitData(unsigned char *pattern, OSContStatus *data) {
    unsigned char *ptr;
    __OSContRequesFormat packet;
    int i;
    unsigned char bits;
    bits = 0;
    ptr = (unsigned char *)&__osPfsPifRam;
    for (i = 0; i < D_800970E4;
         i++, ptr += sizeof(__OSContRequesFormat), data++) {
        packet = *(__OSContRequesFormat *)ptr;
        data->errno = (packet.rxsize & 0xc0) >> 4;
        if (data->errno == 0) {
            data->type = (packet.typel << 8) | packet.typeh;
            data->status = packet.status;
            bits |= 1 << i;
        }
    }
    *pattern = bits;
}
