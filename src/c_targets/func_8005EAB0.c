#include "offroad_names.h"
#include "offroad_os.h"
extern int __osCheckId(OSPfs *pfs);
extern int osPfsFindFile(OSPfs *pfs,
                        unsigned short company_code,
                        unsigned int game_code,
                        unsigned char *game_name,
                        unsigned char *ext_name, int *file_number);
extern int osPfsFreeBlocks(OSPfs *pfs, int *bytes_unused);
extern int __osPfsRWInode(OSPfs *pfs,
                        __OSInode *inode,
                        unsigned char flag, unsigned char bank);
extern int __osPfsDeclearPage(OSPfs *pfs,
                        __OSInode *inode,
                        int file_size_in_pages, int *first_page,
                        unsigned char bank, int *decleared, int *last_page);
extern int __osContRamWrite(void *queue, int channel, unsigned short address,
                        unsigned char *buffer, int force);
/* osPfsAllocateFile: create a Controller Pak file: find a free directory
 * entry, chain free pages across banks into its inode list and write the
 * directory entry. */
int osPfsAllocateFile(OSPfs *pfs, unsigned short company_code,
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
    __OSInode inode;
    __OSInode backup_inode;
    __OSDir directory;
    unsigned char bank;
    unsigned char old_bank;
    int first_time;
    int bytes_unused;
    __OSInodeUnit first_page;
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
                    first_page.inode_t.page = start_page;
                    first_page.inode_t.bank = bank;
                } else {
                    backup_inode.inode_page[old_last_page].inode_t.bank = bank;
                    backup_inode.inode_page[old_last_page].inode_t.page = start_page;
                    result = __osPfsRWInode(pfs, &backup_inode, 1, old_bank);
                    if (result != 0) return result;
                }
                for (j = 0; j < 128; j++)
                    backup_inode.inode_page[j].ipage = inode.inode_page[j].ipage;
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
        backup_inode.inode_page[old_last_page].inode_t.bank = bank;
        backup_inode.inode_page[old_last_page].inode_t.page = start_page;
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
