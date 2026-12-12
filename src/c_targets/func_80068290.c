#include "offroad_names.h"
typedef struct {
    unsigned char dummy;
    unsigned char txsize;
    unsigned char rxsize;
    unsigned char command;
    unsigned char typeh;
    unsigned char typel;
    unsigned char status;
    unsigned char dummy1;
} SemanticInitPacket;
typedef struct {
    unsigned short type;
    unsigned char status;
    unsigned char error;
} SemanticContStatus;
extern unsigned char __osPfsPifRam[64];
extern unsigned char D_800970E4;
void __osPfsGetInitData(unsigned char *pattern, SemanticContStatus *data) {
    unsigned char *ptr;
    SemanticInitPacket packet;
    int i;
    unsigned char bits;
    bits = 0;
    ptr = __osPfsPifRam;
    for (i = 0; i < D_800970E4;
         i++, ptr += sizeof(SemanticInitPacket), data++) {
        packet = *(SemanticInitPacket *)ptr;
        data->error = (packet.rxsize & 0xc0) >> 4;
        if (data->error == 0) {
            data->type = (packet.typel << 8) | packet.typeh;
            data->status = packet.status;
            bits |= 1 << i;
        }
    }
    *pattern = bits;
}
