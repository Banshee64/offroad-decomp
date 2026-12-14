#include "offroad_names.h"
#include "offroad_os.h"
extern long __osBlockSum(OSPfs *pfs, unsigned char page_number,
                         unsigned short *sum, unsigned char bank);
/* __osPfsReleasePages: walk a file's page chain within one bank, marking
 * pages free and summing them; returns where the chain continues. */
long __osPfsReleasePages(OSPfs *pfs, __OSInode *inode,
                   unsigned char start_page, unsigned short *sum,
                   unsigned char bank, __OSInodeUnit *last_page,
                   int flag) {
    __OSInodeUnit next_page;
    __OSInodeUnit old_page;
    long result;
    int offset;
    result = 0;
    next_page = inode->inode_page[start_page];
    if (next_page.ipage != 1)
        offset = (next_page.inode_t.bank > 0) ? 1 : pfs->inode_start_page;
    else
        offset = (bank > 0) ? 1 : pfs->inode_start_page;
    if (next_page.inode_t.page < offset && next_page.ipage != 1) return 3;
    *last_page = next_page;
    if (flag == 1) inode->inode_page[start_page].ipage = 3;
    result = __osBlockSum(pfs, start_page, sum, bank);
    if (result != 0) return result;
    if (next_page.ipage == 1) return 0;
    while (next_page.ipage >= pfs->inode_start_page) {
        old_page = next_page;
        next_page = inode->inode_page[next_page.inode_t.page];
        inode->inode_page[old_page.inode_t.page].ipage = 3;
        result = __osBlockSum(pfs, old_page.inode_t.page, sum, bank);
        if (result != 0) return result;
        if (next_page.inode_t.bank != bank) break;
    }
    if (next_page.ipage >= pfs->inode_start_page) {
        inode->inode_page[next_page.inode_t.page].ipage = 3;
    }
    *last_page = next_page;
    return 0;
}
