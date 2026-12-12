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
} SemanticAllocatePfs;
typedef union {
    unsigned short value;
    struct { unsigned char bank; unsigned char page; } fields;
} SemanticAllocatePage;
typedef struct { SemanticAllocatePage page[128]; } SemanticAllocateInode;
typedef struct {
    unsigned int game_code;
    unsigned short company_code;
    SemanticAllocatePage start_page;
    unsigned char status;
    unsigned char reserved;
    unsigned short data_sum;
    unsigned char ext_name[4];
    unsigned char game_name[16];
} SemanticAllocateDir;
extern int __osCheckId(SemanticAllocatePfs *pfs);
extern int osPfsFindFile(SemanticAllocatePfs *pfs,
                        unsigned short company_code,
                        unsigned int game_code,
                        unsigned char *game_name,
                        unsigned char *ext_name, int *file_number);
extern int osPfsFreeBlocks(SemanticAllocatePfs *pfs, int *bytes_unused);
extern int __osPfsRWInode(SemanticAllocatePfs *pfs,
                        SemanticAllocateInode *inode,
                        unsigned char flag, unsigned char bank);
extern int __osPfsDeclearPage(SemanticAllocatePfs *pfs,
                        SemanticAllocateInode *inode,
                        int file_size_in_pages, int *first_page,
                        unsigned char bank, int *decleared, int *last_page);
extern int __osContRamWrite(void *queue, int channel, unsigned short address,
                        unsigned char *buffer, int force);
int osPfsAllocateFile(SemanticAllocatePfs *pfs, unsigned short company_code,
                  unsigned int game_code, unsigned char *game_name,
                  unsigned char *ext_name, int file_size_in_bytes,
                  int *file_number) {
    int start_page;
    int decleared;
    int last_page;
    int old_last_page;
    int j;
    int result;
    int file_size_in_pages;
    SemanticAllocateInode inode;
    SemanticAllocateInode backup_inode;
    SemanticAllocateDir directory;
    unsigned char bank;
    unsigned char old_bank;
    int first_time;
    int bytes_unused;
    SemanticAllocatePage first_page;
    old_last_page = 0;
    result = 0;
    old_bank = 0;
    first_time = 0;
    if (company_code == 0 || game_code == 0) return 5;
    file_size_in_pages = (file_size_in_bytes + 255) / 256;
    if ((pfs->status & 1) == 0) return 5;
    result = __osCheckId(pfs);
    if (result == 2) return result;
    result = osPfsFindFile(pfs, company_code, game_code, game_name,
                           ext_name, file_number);
    if (result != 0) {
        if (result != 5) return result;
    }
    if (*file_number != -1) return 9;
    result = osPfsFreeBlocks(pfs, &bytes_unused);
    if (file_size_in_bytes > bytes_unused) return 7;
    if (file_size_in_pages != 0) {
        result = osPfsFindFile(pfs, 0, 0, 0, 0, file_number);
        if (result != 0) {
            if (result != 5) return result;
        }
        if (*file_number == -1) return 8;
        for (bank = 0; bank < pfs->banks; bank++) {
            result = __osPfsRWInode(pfs, &inode, 0, bank);
            if (result != 0) return result;
            result = __osPfsDeclearPage(pfs, &inode, file_size_in_pages,
                                   &start_page, bank, &decleared, &last_page);
            if (result != 0) return result;
            if (start_page != -1) {
                if (first_time == 0) {
                    first_page.fields.page = start_page;
                    first_page.fields.bank = bank;
                } else {
                    backup_inode.page[old_last_page].fields.bank = bank;
                    backup_inode.page[old_last_page].fields.page = start_page;
                    result = __osPfsRWInode(pfs, &backup_inode, 1, old_bank);
                    if (result != 0) return result;
                }
                for (j = 0; j < 128; j++)
                    backup_inode.page[j].value = inode.page[j].value;
                old_last_page = last_page;
                old_bank = bank;
                first_time++;
                if (file_size_in_pages > decleared)
                    file_size_in_pages -= decleared;
                else {
                    file_size_in_pages = 0;
                    break;
                }
            }
        }
        if (file_size_in_pages > 0 || start_page == -1) return 3;
        backup_inode.page[old_last_page].fields.bank = bank;
        backup_inode.page[old_last_page].fields.page = start_page;
        result = __osPfsRWInode(pfs, &backup_inode, 1, old_bank);
        if (result != 0) return result;
        directory.start_page = first_page;
        directory.company_code = company_code;
        directory.game_code = game_code;
        directory.data_sum = 0;
        for (j = 0; j < 16; j++) directory.game_name[j] = *game_name++;
        for (j = 0; j < 4; j++) directory.ext_name[j] = *ext_name++;
        result = __osContRamWrite(pfs->queue, pfs->channel,
            pfs->dir_table + *file_number, (unsigned char *)&directory, 0);
        if (result != 0) return result;
        return result;
    }
    return 5;
}
