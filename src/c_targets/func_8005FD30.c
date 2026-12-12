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
} SemanticFreePfs;
typedef struct { unsigned short page[128]; } SemanticFreeInode;
extern int func_80067550(SemanticFreePfs *pfs);
extern int func_80067614(SemanticFreePfs *pfs, SemanticFreeInode *inode,
                        unsigned char flag, unsigned char bank);
int osPfsFreeBlocks(SemanticFreePfs *pfs, int *bytes_unused) {
    int i;
    int pages;
    SemanticFreeInode inode;
    int result;
    unsigned char bank;
    int offset;
    pages = 0;
    if ((pfs->status & 1) == 0) return 5;
    result = func_80067550(pfs);
    if (result == 2) return result;
    for (bank = 0; bank < pfs->banks; bank++) {
        result = func_80067614(pfs, &inode, 0, bank);
        if (result != 0) return result;
        if (bank > 0) offset = 1;
        else offset = pfs->inode_start_page;
        for (i = offset; i < 128; i++) {
            if (inode.page[i] == 3) pages++;
        }
    }
    *bytes_unused = pages * 256;
    return 0;
}
