typedef struct {
    unsigned char dummy;
    unsigned char txsize;
    unsigned char rxsize;
    unsigned char command;
    unsigned short address;
    unsigned char data[32];
    unsigned char datacrc;
} SemanticRamReadPacket;
extern unsigned char D_8012C2E8[64];
extern unsigned char D_80102110;
extern void func_800665A4(void);
extern void func_80066610(void);
extern void func_80066924(int channel, unsigned short address);
extern int func_80066490(int direction, void *address);
extern int func_800623F0(void *queue, void *message, int flags);
extern unsigned char func_80066688(unsigned char *data);
extern int func_800601B0(void *queue, int channel);
int func_800666F0(void *queue, int channel, unsigned short address,
                  unsigned char *buffer) {
    int result;
    int i;
    unsigned char *ptr;
    SemanticRamReadPacket packet;
    int retry;
    result = 0;
    ptr = D_8012C2E8;
    retry = 2;
    func_800665A4();
    D_80102110 = 2;
    func_80066924(channel, address);
    result = func_80066490(1, D_8012C2E8);
    func_800623F0(queue, 0, 1);
    do {
        result = func_80066490(0, D_8012C2E8);
        func_800623F0(queue, 0, 1);
        ptr = D_8012C2E8;
        if (channel != 0) {
            for (i = 0; i < channel; i++) ptr++;
        }
        packet = *(SemanticRamReadPacket *)ptr;
        result = (packet.rxsize & 0xc0) >> 4;
        if (result == 0) {
            unsigned char crc = func_80066688(packet.data);
            if (crc != packet.datacrc) {
                result = func_800601B0(queue, channel);
                if (result != 0) {
                    func_80066610();
                    return result;
                }
                result = 4;
            } else {
                for (i = 0; i < 32; i++) *buffer++ = packet.data[i];
            }
        } else {
            result = 1;
        }
        if (result != 4) break;
    } while (retry-- >= 0);
    func_80066610();
    return result;
}
