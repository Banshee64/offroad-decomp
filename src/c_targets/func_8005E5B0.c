#include "offroad_scheduler_matching.h"

typedef struct {
    u8 dummy;
    u8 tx_size;
    u8 rx_size;
    u8 command;
    u16 button;
    signed char stick_x;
    signed char stick_y;
} OffroadContReadFormat;

typedef struct {
    u16 button;
    signed char stick_x;
    signed char stick_y;
    u8 error;
    u8 reserved;
} OffroadContPad;

extern u8 D_800970E4;
extern u8 D_80094B00[];

/* Decode each controller response record from the PIF DMA buffer. */
void osContGetReadData(OffroadContPad *data) {
    u8 *input = D_80094B00;
    s32 index;
    OffroadContReadFormat read_format;

    for (index = 0; index < D_800970E4; index++, input += 8, data++) {
        read_format = *(OffroadContReadFormat *)input;
        data->error = (read_format.rx_size & 0xc0) >> 4;
        if (data->error == 0) {
            data->button = read_format.button;
            data->stick_x = read_format.stick_x;
            data->stick_y = read_format.stick_y;
        }
    }
}
