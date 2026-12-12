#include "offroad_names.h"
typedef struct {
    int status;
    void *queue;
    int channel;
    unsigned char id[32];
    unsigned char label[32];
    int version;
    int dir_size;
    int inode_table;
    int minode_table;
    int dir_table;
    int inode_start_page;
    unsigned char banks;
    unsigned char activebank;
} SemanticMotorInitPfs;
typedef struct {
    unsigned int ram[15];
    unsigned int status;
} SemanticMotorPifRam;
typedef struct {
    unsigned char dummy;
    unsigned char txsize;
    unsigned char rxsize;
    unsigned char command;
    unsigned short address;
    unsigned char data[32];
    unsigned char data_crc;
} SemanticMotorInitFormat;
extern unsigned char D_800962D8[32];
extern unsigned char D_80090498[32];
extern SemanticMotorPifRam D_80096188[4];
extern SemanticMotorPifRam D_8012C020[4];
extern unsigned char __osContAddressCrc(unsigned short address);
extern int __osContRamWrite(void *queue, int channel, unsigned short address,
                        unsigned char *buffer, int force);
extern int __osContRamRead(void *queue, int channel, unsigned short address,
                        unsigned char *buffer);
static __inline void semantic_make_motor_data(
        int channel, unsigned short address, unsigned char *buffer,
        SemanticMotorPifRam *motor_data) {
    unsigned char *pointer;
    SemanticMotorInitFormat command;
    int i;
    pointer = (unsigned char *)motor_data->ram;
    for (i = 0; i < 15; i++) motor_data->ram[i] = 0;
    motor_data->status = 1;
    command.dummy = -1;
    command.txsize = 0x23;
    command.rxsize = 1;
    command.command = 3;
    command.address = (address << 5) | __osContAddressCrc(address);
    command.data_crc = -1;
    for (i = 0; i < 32; i++) command.data[i] = *buffer++;
    if (channel != 0) {
        for (i = 0; i < channel; i++) *pointer++ = 0;
    }
    *(SemanticMotorInitFormat *)pointer = command;
    pointer += sizeof(SemanticMotorInitFormat);
    pointer[0] = 0xfe;
}
int osMotorInit(void *queue, SemanticMotorInitPfs *pfs, int channel) {
    int i;
    int result;
    unsigned char temporary[32];
    pfs->queue = queue;
    pfs->channel = channel;
    pfs->status = 0;
    pfs->activebank = 128;
    for (i = 0; i < 32; i++) temporary[i] = 128;
    result = __osContRamWrite(queue, channel, 1024, temporary, 0);
    if (result == 2)
        result = __osContRamWrite(queue, channel, 1024, temporary, 0);
    if (result != 0) return result;
    result = __osContRamRead(queue, channel, 1024, temporary);
    if (result == 2) result = 4;
    if (result != 0) return result;
    if (temporary[31] != 128) return 11;
    for (i = 0; i < 32; i++) {
        D_800962D8[i] = 1;
        D_80090498[i] = 0;
    }
    semantic_make_motor_data(channel, 1536, D_800962D8,
                             &D_80096188[channel]);
    semantic_make_motor_data(channel, 1536, D_80090498,
                             &D_8012C020[channel]);
    return 0;
}
