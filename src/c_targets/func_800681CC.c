#include "offroad_names.h"
/* OFFROAD_TRAILING_ZERO_PADDING */
typedef struct {
    unsigned char dummy;
    unsigned char txsize;
    unsigned char rxsize;
    unsigned char command;
    unsigned char typeh;
    unsigned char typel;
    unsigned char status;
    unsigned char dummy1;
} SemanticRequestPacket;
typedef struct {
    unsigned int ram[15];
    unsigned int status;
} SemanticRequestPifRam;
extern SemanticRequestPifRam __osPfsPifRam;
extern unsigned char D_80102110;
extern unsigned char D_800970E4;
void __osPfsRequestData(unsigned char command) {
    unsigned char *ptr;
    unsigned int *pif_status;
    SemanticRequestPacket packet;
    int i;
    D_80102110 = command;
    for (i = 15; i >= 0; i--) ((unsigned int *)&__osPfsPifRam)[i] = 0;
    pif_status = &__osPfsPifRam.status;
    ptr = (unsigned char *)pif_status - 60;
    *pif_status = 1;
    packet.dummy = 0xff;
    packet.txsize = 1;
    packet.rxsize = 3;
    packet.command = command;
    packet.typeh = 0xff;
    packet.typel = 0xff;
    packet.status = 0xff;
    packet.dummy1 = 0xff;
    for (i = 0; i < D_800970E4; i++) {
        *(SemanticRequestPacket *)ptr = packet;
        ptr += sizeof(SemanticRequestPacket);
    }
    *ptr = 0xfe;
}
