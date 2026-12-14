#include "offroad_names.h"
#include "offroad_os.h"
extern int __osClearPage(OSPfs *pfs, int page_number,
                        unsigned char *data, unsigned char bank);
/* __osPfsDeclearPage: claim up to the wanted number of free pages in one
 * bank's inode, chaining and clearing them; returns the first and last page. */
int __osPfsDeclearPage(OSPfs *pfs, __OSInode *inode,
                  int file_size_in_pages, int *first_page,
                  unsigned char bank, int *decleared, int *last_page) {
    int j;
    int start_page;
    int old_page;
    unsigned char data[32];
    int i;
    int result;
    int offset;
    result = 0;
    offset = 1;
    if (bank == 0) offset = pfs->inode_start_page;
    for (j = offset; j < 128; j++) {
        if (inode->inode_page[j].ipage == 3) break;
    }
    if (j == 128) {
        *first_page = -1;
        return result;
    }
    for (i = 0; i < 32; i++) data[i] = 0;
    start_page = j;
    *decleared = 1;
    old_page = j++;
    while (file_size_in_pages > *decleared && j < 128) {
        if (inode->inode_page[j].ipage == 3) {
            inode->inode_page[old_page].inode_t.bank = bank;
            inode->inode_page[old_page].inode_t.page = j;
            result = __osClearPage(pfs, old_page, data, bank);
            if (result != 0) return result;
            old_page = j;
            (*decleared)++;
        }
        j++;
    }
    *first_page = start_page;
    if (j == 128) {
        if (file_size_in_pages > *decleared) {
            *last_page = old_page;
            return result;
        }
    }
    inode->inode_page[old_page].ipage = 1;
    result = __osClearPage(pfs, old_page, data, bank);
    *last_page = 0;
    return result;
}
