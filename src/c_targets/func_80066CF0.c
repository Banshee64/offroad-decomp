/* OFFROAD_TRAILING_ZERO_PADDING */
typedef struct {
    unsigned char dummy;
    unsigned char txsize;
    unsigned char rxsize;
    unsigned char command;
    unsigned short address;
    unsigned char data[32];
    unsigned char datacrc;
} SemanticWritePacket;
typedef struct {
    unsigned int ram[15];
    unsigned int status;
} SemanticWritePifRam;
extern SemanticWritePifRam D_8012C2E8;
extern unsigned char func_80066640(unsigned short address);
void func_80066CF0(int channel, unsigned short address, unsigned char *buffer) {
    unsigned char *ptr;
    SemanticWritePacket packet;
    int i;
    ptr = (unsigned char *)D_8012C2E8.ram;
    for (i = 15; i >= 0; i--) ((unsigned int *)&D_8012C2E8)[i] = 0;
    D_8012C2E8.status = 1;
    packet.dummy = 0xff;
    packet.txsize = 0x23;
    packet.rxsize = 1;
    packet.command = 3;
    packet.address = (address << 5) | func_80066640(address);
    packet.datacrc = 0xff;
    for (i = 0; i < 32; i++) packet.data[i] = *buffer++;
    if (channel != 0) {
        for (i = 0; i < channel; i++) *ptr++ = 0;
    }
    *(SemanticWritePacket *)ptr = packet;
    ptr += sizeof(SemanticWritePacket);
    ptr[0] = 0xfe;
}
