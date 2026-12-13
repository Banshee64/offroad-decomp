#include "offroad_scheduler_matching.h"
#include "offroad_os.h"

extern u8 D_800970E4;
extern OSPifRam D_80094B00; /* __osContPifRam */

/* Decode PIF status replies and return a bit for every present controller. */
void __osContGetInitData(u8 *pattern, OSContStatus *data) {
    u8 *input;
    __OSContRequesFormat request;
    s32 index;
    u8 bits;

    bits = 0;
    input = (u8 *)&D_80094B00;
    for (index = 0; index < D_800970E4; index++, input += sizeof(request), data++) {
        request = *(__OSContRequesFormat *)input;
        data->errno = (request.rxsize & 0xc0) >> 4;
        if (data->errno == 0) {
            data->type = (request.typel << 8) | request.typeh;
            data->status = request.status;
            bits |= 1 << index;
        }
    }
    *pattern = bits;
}
