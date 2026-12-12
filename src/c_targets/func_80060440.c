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
} SemanticMotorPfs;
typedef struct {
    unsigned char dummy;
    unsigned char txsize;
    unsigned char rxsize;
    unsigned char command;
    unsigned short address;
    unsigned char data[32];
    unsigned char data_crc;
} SemanticMotorFormat;
extern unsigned char __osPfsPifRam[64];
extern unsigned char D_80096188[4][64];
extern unsigned char D_80102110;
extern void __osSiGetAccess(void);
extern void __osSiRelAccess(void);
extern int __osSiRawStartDma(int direction, void *address);
extern int func_800623F0(void *queue, void *message, int flags);
int osMotorStart(SemanticMotorPfs *pfs) {
    int i;
    int result;
    unsigned char *pointer;
    SemanticMotorFormat response;
    pointer = __osPfsPifRam;
    __osSiGetAccess();
    D_80102110 = 3;
    __osSiRawStartDma(1, D_80096188[pfs->channel]);
    func_800623F0(pfs->queue, 0, 1);
    result = __osSiRawStartDma(0, __osPfsPifRam);
    func_800623F0(pfs->queue, 0, 1);
    pointer = __osPfsPifRam;
    if (pfs->channel != 0) {
        for (i = 0; i < pfs->channel; i++) pointer++;
    }
    response = *(SemanticMotorFormat *)pointer;
    result = (response.rxsize & 0xc0) >> 4;
    if (result == 0 && response.data_crc != 0xeb) result = 4;
    __osSiRelAccess();
    return result;
}
