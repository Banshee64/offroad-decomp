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
extern unsigned char D_8012C2E8[64];
extern unsigned char D_80096188[4][64];
extern unsigned char D_80102110;
extern void func_800665A4(void);
extern void func_80066610(void);
extern int func_80066490(int direction, void *address);
extern int func_800623F0(void *queue, void *message, int flags);
int osMotorStart(SemanticMotorPfs *pfs) {
    int i;
    int result;
    unsigned char *pointer;
    SemanticMotorFormat response;
    pointer = D_8012C2E8;
    func_800665A4();
    D_80102110 = 3;
    func_80066490(1, D_80096188[pfs->channel]);
    func_800623F0(pfs->queue, 0, 1);
    result = func_80066490(0, D_8012C2E8);
    func_800623F0(pfs->queue, 0, 1);
    pointer = D_8012C2E8;
    if (pfs->channel != 0) {
        for (i = 0; i < pfs->channel; i++) pointer++;
    }
    response = *(SemanticMotorFormat *)pointer;
    result = (response.rxsize & 0xc0) >> 4;
    if (result == 0 && response.data_crc != 0xeb) result = 4;
    func_80066610();
    return result;
}
