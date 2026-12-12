#include "offroad_scheduler_matching.h"

typedef struct {
    u8 dummy;
    u8 tx_size;
    u8 rx_size;
    u8 command;
    u8 type_h;
    u8 type_l;
    u8 status;
    u8 dummy_1;
} OffroadContRequestFormat;

typedef struct {
    u16 type;
    u8 status;
    u8 error;
} OffroadContStatus;

extern u8 D_800970E4;
extern u8 D_80094B00[];

/* Decode PIF status replies and return a bit for every present controller. */
void __osContGetInitData(u8 *pattern, OffroadContStatus *data) {
    u8 *input;
    OffroadContRequestFormat request;
    s32 index;
    u8 bits;

    bits = 0;
    input = D_80094B00;
    for (index = 0; index < D_800970E4; index++, input += sizeof(request), data++) {
        request = *(OffroadContRequestFormat *)input;
        data->error = (request.rx_size & 0xc0) >> 4;
        if (data->error == 0) {
            data->type = (request.type_l << 8) | request.type_h;
            data->status = request.status;
            bits |= 1 << index;
        }
    }
    *pattern = bits;
}
