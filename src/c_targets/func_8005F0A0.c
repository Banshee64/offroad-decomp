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
} SemanticDeletePfs;
typedef union {
    unsigned short value;
    struct { unsigned char bank; unsigned char page; } fields;
} SemanticDeletePage;
typedef struct { SemanticDeletePage page[128]; } SemanticDeleteInode;
typedef struct {
    unsigned int game_code;
    unsigned short company_code;
    SemanticDeletePage start_page;
    unsigned char status;
    unsigned char reserved;
    unsigned short data_sum;
    unsigned char ext_name[4];
    unsigned char game_name[16];
} SemanticDeleteDir;
extern int __osCheckId(SemanticDeletePfs *pfs);
extern int __osPfsSelectBank(SemanticDeletePfs *pfs);
extern int osPfsFindFile(SemanticDeletePfs *pfs, unsigned short company_code,
                        unsigned int game_code, unsigned char *game_name,
                        unsigned char *ext_name, int *file_number);
extern int __osContRamRead(void *queue, int channel, unsigned short address,
                        unsigned char *buffer);
extern int __osPfsRWInode(SemanticDeletePfs *pfs, SemanticDeleteInode *inode,
                        unsigned char flag, unsigned char bank);
extern int __osPfsReleasePages(SemanticDeletePfs *pfs, SemanticDeleteInode *inode,
                        unsigned char start_page, unsigned short *sum,
                        unsigned char bank, SemanticDeletePage *last_page,
                        int flag);
extern int __osContRamWrite(void *queue, int channel, unsigned short address,
                        unsigned char *buffer, int force);
int osPfsDeleteFile(SemanticDeletePfs *pfs, unsigned short company_code,
                  unsigned int game_code, unsigned char *game_name,
                  unsigned char *ext_name) {
    int file_number;
    int i;
    int result;
    SemanticDeleteInode inode;
    SemanticDeleteDir directory;
    unsigned short sum;
    SemanticDeletePage last_page;
    unsigned char start_page;
    unsigned char bank;
    sum = 0;
    if (company_code == 0 || game_code == 0) return 5;
    if ((pfs->status & 1) == 0) return 5;
    result = __osCheckId(pfs);
    if (result == 2) return result;
    if (pfs->activebank != 0) {
        pfs->activebank = 0;
        result = __osPfsSelectBank(pfs);
        if (result != 0) return result;
    }
    result = osPfsFindFile(pfs, company_code, game_code, game_name,
                           ext_name, &file_number);
    if (result != 0) return result;
    if (file_number == -1) return 5;
    result = __osContRamRead(pfs->queue, pfs->channel,
        pfs->dir_table + file_number, (unsigned char *)&directory);
    if (result != 0) return result;
    start_page = directory.start_page.fields.page;
    for (bank = directory.start_page.fields.bank; bank < pfs->banks;) {
        result = __osPfsRWInode(pfs, &inode, 0, bank);
        if (result != 0) return result;
        result = __osPfsReleasePages(pfs, &inode, start_page, &sum, bank,
                               &last_page, 1);
        if (result != 0) return result;
        result = __osPfsRWInode(pfs, &inode, 1, bank);
        if (result != 0) return result;
        if (last_page.value == 1) break;
        bank = last_page.fields.bank;
        start_page = last_page.fields.page;
    }
    if (bank >= pfs->banks) return 3;
    directory.game_code = 0;
    directory.company_code = 0;
    directory.start_page.value = 0;
    directory.data_sum = 0;
    for (i = 0; i < 16; i++) directory.game_name[i] = 0;
    for (i = 0; i < 4; i++) directory.ext_name[i] = 0;
    directory.status = 0;
    result = __osContRamWrite(pfs->queue, pfs->channel,
        pfs->dir_table + file_number, (unsigned char *)&directory, 0);
    return result;
}
