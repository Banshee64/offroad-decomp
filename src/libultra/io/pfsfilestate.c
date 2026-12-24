/* libultra: osPfsFileState. One retail object (pfsfilestate.o in the SDK archive). */
/* module: 0x8005F960 0x8005FBA0 */
#include "offroad_names.h"
#include "offroad_os.h"

extern int __osCheckId(OSPfs *pfs);
extern int __osPfsSelectBank(OSPfs *pfs);
extern int __osContRamRead(void *queue, int channel, unsigned short address,
                        unsigned char *buffer);
extern int __osPfsRWInode(OSPfs *pfs, __OSInode *inode,
                        unsigned char flag, unsigned char bank);
/* osPfsFileState: count a file's pages and copy its directory entry
 * (size, company/game codes, names) to state. */
int osPfsFileState(OSPfs *pfs, int file_number,
                  OSPfsState *state) {
    int result;
    int pages;
    __OSInode inode;
    __OSDir directory;
    __OSInodeUnit next_page;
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
    if (directory.start_page.ipage < pfs->inode_start_page) return 3;
    pages = 0;
    start_page = directory.start_page.inode_t.page;
    bank = directory.start_page.inode_t.bank;
    while (bank < pfs->banks) {
        result = __osPfsRWInode(pfs, &inode, 0, bank);
        if (result != 0) return result;
        next_page = inode.inode_page[start_page];
        pages++;
        while (next_page.ipage >= pfs->inode_start_page) {
            pages++;
            next_page = inode.inode_page[next_page.inode_t.page];
            if (next_page.inode_t.bank != bank) {
                bank = next_page.inode_t.bank;
                start_page = next_page.inode_t.page;
                break;
            }
        }
        if (next_page.ipage == 1) break;
    }
    if (next_page.ipage != 1) return 3;
    state->file_size = pages * 256;
    state->company_code = directory.company_code;
    state->game_code = directory.game_code;
    for (i = 0; i < 16; i++) state->game_name[i] = directory.game_name[i];
    for (i = 0; i < 4; i++) state->ext_name[i] = directory.ext_name[i];
    return 0;
}
