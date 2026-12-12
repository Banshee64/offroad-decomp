#include "offroad_names.h"
/* OFFROAD_TRAILING_ZERO_PADDING */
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
} SemanticStatePfs;
typedef struct { unsigned short page[128]; } SemanticStateInode;
typedef union {
    unsigned short value;
    struct {
        unsigned char bank;
        unsigned char page;
    } fields;
} SemanticStatePage;
typedef struct {
    unsigned int game_code;
    unsigned short company_code;
    SemanticStatePage start_page;
    unsigned char status;
    unsigned char reserved;
    unsigned short data_sum;
    unsigned char ext_name[4];
    unsigned char game_name[16];
} SemanticStateDir;
typedef struct {
    int file_size;
    unsigned int game_code;
    unsigned short company_code;
    unsigned char ext_name[4];
    unsigned char game_name[16];
} SemanticFileState;
extern int __osCheckId(SemanticStatePfs *pfs);
extern int __osPfsSelectBank(SemanticStatePfs *pfs);
extern int __osContRamRead(void *queue, int channel, unsigned short address,
                        unsigned char *buffer);
extern int __osPfsRWInode(SemanticStatePfs *pfs, SemanticStateInode *inode,
                        unsigned char flag, unsigned char bank);
int osPfsFileState(SemanticStatePfs *pfs, int file_number,
                  SemanticFileState *state) {
    int result;
    int pages;
    SemanticStateInode inode;
    SemanticStateDir directory;
    unsigned short next_page;
    int i;
    unsigned char bank;
    unsigned char start_page;
    if (file_number >= pfs->dir_size || file_number < 0) return 5;
    if ((pfs->status & 1) == 0) return 5;
    result = __osCheckId(pfs);
    if (result == 2) return result;
    if (pfs->activebank != 0) {
        pfs->activebank = 0;
        result = __osPfsSelectBank(pfs);
        if (result != 0) return result;
    }
    result = __osContRamRead(pfs->queue, pfs->channel,
        pfs->dir_table + file_number, (unsigned char *)&directory);
    if (result != 0) return result;
    if (directory.company_code == 0 || directory.game_code == 0) return 5;
    if (directory.start_page.value < pfs->inode_start_page) return 3;
    pages = 0;
    start_page = directory.start_page.fields.page;
    bank = directory.start_page.fields.bank;
    while (bank < pfs->banks) {
        result = __osPfsRWInode(pfs, &inode, 0, bank);
        if (result != 0) return result;
        next_page = inode.page[start_page];
        pages++;
        while (next_page >= pfs->inode_start_page) {
            pages++;
            next_page = inode.page[next_page & 0xff];
            if ((next_page >> 8) != bank) {
                bank = next_page >> 8;
                start_page = next_page & 0xff;
                break;
            }
        }
        if (next_page == 1) break;
    }
    if (next_page != 1) return 3;
    state->file_size = pages * 256;
    state->company_code = directory.company_code;
    state->game_code = directory.game_code;
    for (i = 0; i < 16; i++) state->game_name[i] = directory.game_name[i];
    for (i = 0; i < 4; i++) state->ext_name[i] = directory.ext_name[i];
    return 0;
}
