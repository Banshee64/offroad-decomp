#include "offroad_names.h"
#include "offroad_os.h"
extern int __osCheckId(OSPfs *pfs);
extern int __osPfsSelectBank(OSPfs *pfs);
extern int osPfsFindFile(OSPfs *pfs, unsigned short company_code,
                        unsigned int game_code, unsigned char *game_name,
                        unsigned char *ext_name, int *file_number);
extern int __osContRamRead(void *queue, int channel, unsigned short address,
                        unsigned char *buffer);
extern int __osPfsRWInode(OSPfs *pfs, __OSInode *inode,
                        unsigned char flag, unsigned char bank);
extern int __osPfsReleasePages(OSPfs *pfs, __OSInode *inode,
                        unsigned char start_page, unsigned short *sum,
                        unsigned char bank, __OSInodeUnit *last_page,
                        int flag);
extern int __osContRamWrite(void *queue, int channel, unsigned short address,
                        unsigned char *buffer, int force);
/* osPfsDeleteFile: free every page of a Controller Pak file across banks
 * and clear its directory entry. */
int osPfsDeleteFile(OSPfs *pfs, unsigned short company_code,
                  unsigned int game_code, unsigned char *game_name,
                  unsigned char *ext_name) {
    int file_number;
    int i;
    int result;
    __OSInode inode;
    __OSDir directory;
    unsigned short sum;
    __OSInodeUnit last_page;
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
    start_page = directory.start_page.inode_t.page;
    for (bank = directory.start_page.inode_t.bank; bank < pfs->banks;) {
        result = __osPfsRWInode(pfs, &inode, 0, bank);
        if (result != 0) return result;
        result = __osPfsReleasePages(pfs, &inode, start_page, &sum, bank,
                               &last_page, 1);
        if (result != 0) return result;
        result = __osPfsRWInode(pfs, &inode, 1, bank);
        if (result != 0) return result;
        if (last_page.ipage == 1) break;
        bank = last_page.inode_t.bank;
        start_page = last_page.inode_t.page;
    }
    if (bank >= pfs->banks) return 3;
    directory.game_code = 0;
    directory.company_code = 0;
    directory.start_page.ipage = 0;
    directory.data_sum = 0;
    for (i = 0; i < 16; i++) directory.game_name[i] = 0;
    for (i = 0; i < 4; i++) directory.ext_name[i] = 0;
    directory.status = 0;
    result = __osContRamWrite(pfs->queue, pfs->channel,
        pfs->dir_table + file_number, (unsigned char *)&directory, 0);
    return result;
}
