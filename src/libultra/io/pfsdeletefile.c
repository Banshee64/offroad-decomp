/* libultra: osPfsDeleteFile, __osPfsReleasePages, __osBlockSum. One retail object (pfsdeletefile.o in the SDK archive). */
/* module: 0x8005F0A0 0x8005F540 */
#include "offroad_names.h"
#include "offroad_os.h"

extern int __osCheckId(OSPfs *pfs);
extern int __osPfsSelectBank(OSPfs *pfs);
extern int __osContRamRead(void *queue, int channel, unsigned short address,
                        unsigned char *buffer);
extern int __osPfsRWInode(OSPfs *pfs, __OSInode *inode,
                        unsigned char flag, unsigned char bank);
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

/* __osPfsReleasePages: walk a file's page chain within one bank, marking
 * pages free and summing them; returns where the chain continues. */
s32 __osPfsReleasePages(OSPfs *pfs, __OSInode *inode,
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

extern int __osContRamRead(void *queue, int channel, unsigned short address,
                        unsigned char *buffer);
extern unsigned short __osSumcalc(unsigned char *data, int count);
/* __osBlockSum: add the checksum of the 8 blocks of one page to *sum. */
s32 __osBlockSum(OSPfs *pfs, unsigned char page_number,
                  unsigned short *sum, unsigned char bank) {
    int i;
    int result;
    unsigned char data[32];
    result = 0;
    pfs->activebank = bank;
    result = __osPfsSelectBank(pfs);
    if (result != 0) return result;
    for (i = 0; i < 8; i++) {
        result = __osContRamRead(pfs->queue, pfs->channel,
            page_number * 8 + i, data);
        if (result != 0) {
            pfs->activebank = 0;
            __osPfsSelectBank(pfs);
            return result;
        }
        *sum = *sum + __osSumcalc(data, sizeof(data));
    }
    pfs->activebank = 0;
    result = __osPfsSelectBank(pfs);
    return result;
}
