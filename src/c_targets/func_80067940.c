#include "offroad_names.h"
#include "offroad_os.h"
extern int __osCheckId(OSPfs *pfs);
extern int __osGetId(OSPfs *pfs);
extern int corrupted_init(OSPfs *pfs,
                        __OSInodeCache *cache);
extern int func_80067EE4(OSPfs *pfs,
                        __OSInodeUnit file_page,
                        __OSInodeCache *cache);
extern int __osContRamRead(void *queue, int channel, unsigned short address,
                        unsigned char *buffer);
extern int __osContRamWrite(void *queue, int channel, unsigned short address,
                        unsigned char *buffer, int force);
extern int __osPfsRWInode(OSPfs *pfs,
                        __OSInode *inode,
                        unsigned char flag, unsigned char bank);
extern int __osPfsSelectBank(OSPfs *pfs);
/*
 * osPfsChecker: repairs a Controller Pak file system: clears directory entries whose
 * page chains are broken or shared with another file (func_80067EE4, the SDK
 * corrupted()), then rebuilds each bank's inode table keeping only the pages
 * still reachable from a file (others become 3, free). Sets status bit 2 if
 * any entry was cleared.
 */
int osPfsChecker(OSPfs *pfs) {
    int i;
    int result;
    __OSInodeUnit nextPage;
    __OSInode fixedInode;
    __OSInode bankInode;
    __OSDir dir;
    __OSInodeUnit fileNextPage[16];
    __OSInodeCache cache;
    int fixed;
    unsigned char bank;
    int curCorrupted;
    int prevCorrupted;
    int offset;
    fixed = 0;
    result = __osCheckId(pfs);
    if (result == 2) result = __osGetId(pfs);
    if (result != 0) return result;
    result = corrupted_init(pfs, &cache);
    if (result != 0) return result;
    for (i = 0; i < pfs->dir_size; i++) {
        result = __osContRamRead(pfs->queue, pfs->channel,
            pfs->dir_table + i, (unsigned char *)&dir);
        if (result != 0) return result;
        if (dir.company_code != 0 && dir.game_code != 0) {
            nextPage = dir.start_page;
            curCorrupted = 0;
            prevCorrupted = 0;
            bank = 0xff;
            while (nextPage.ipage >= pfs->inode_start_page &&
                   nextPage.inode_t.bank < pfs->banks &&
                   nextPage.inode_t.page > 0 &&
                   nextPage.inode_t.page < 128) {
                if (bank != nextPage.inode_t.bank) {
                    bank = nextPage.inode_t.bank;
                    result = __osPfsRWInode(pfs, &bankInode, 0, bank);
                    if (result != 0 && result != 3) return result;
                }
                curCorrupted =
                    func_80067EE4(pfs, nextPage, &cache) -
                    prevCorrupted;
                if (curCorrupted != 0) break;
                prevCorrupted = 1;
                nextPage = bankInode.inode_page[nextPage.inode_t.page];
            }
            if (curCorrupted == 0 && nextPage.ipage == 1) continue;
            dir.company_code = 0;
            dir.game_code = 0;
            dir.start_page.ipage = 0;
            dir.status = 0;
            dir.data_sum = 0;
            if (pfs->activebank != 0) {
                pfs->activebank = 0;
                result = __osPfsSelectBank(pfs);
                if (result != 0) return result;
            }
            result = __osContRamWrite(pfs->queue, pfs->channel,
                pfs->dir_table + i, (unsigned char *)&dir, 0);
            if (result != 0) return result;
            fixed++;
        } else {
            if (dir.company_code == 0 && dir.game_code == 0)
                continue;
            dir.company_code = 0;
            dir.game_code = 0;
            dir.start_page.ipage = 0;
            dir.status = 0;
            dir.data_sum = 0;
            if (pfs->activebank != 0) {
                pfs->activebank = 0;
                result = __osPfsSelectBank(pfs);
                if (result != 0) return result;
            }
            result = __osContRamWrite(pfs->queue, pfs->channel,
                pfs->dir_table + i, (unsigned char *)&dir, 0);
            if (result != 0) return result;
            fixed++;
        }
    }
    for (i = 0; i < pfs->dir_size; i++) {
        result = __osContRamRead(pfs->queue, pfs->channel,
            pfs->dir_table + i, (unsigned char *)&dir);
        if (result != 0) return result;
        if (dir.company_code != 0 && dir.game_code != 0 &&
            dir.start_page.ipage >=
                *(unsigned short *)((unsigned char *)&pfs->inode_start_page + 2)) {
            fileNextPage[i].ipage = dir.start_page.ipage;
        } else {
            fileNextPage[i].ipage = 0;
        }
    }
    for (bank = 0; bank < pfs->banks; bank++) {
        result = __osPfsRWInode(pfs, &bankInode, 0, bank);
        if (result != 0 && result != 3) return result;
        if (bank > 0) offset = 1;
        else offset = pfs->inode_start_page;
        for (i = 0; i < offset; i++)
            fixedInode.inode_page[i].ipage = bankInode.inode_page[i].ipage;
        for (; i < 128; i++) fixedInode.inode_page[i].ipage = 3;
        for (i = 0; i < pfs->dir_size; i++) {
            while (fileNextPage[i].inode_t.bank == bank &&
                   fileNextPage[i].ipage >=
                       *(unsigned short *)((unsigned char *)&pfs->inode_start_page + 2)) {
                unsigned char page = fileNextPage[i].inode_t.page;
                fileNextPage[i] = fixedInode.inode_page[page] =
                    bankInode.inode_page[page];
            }
        }
        result = __osPfsRWInode(pfs, &fixedInode, 1, bank);
        if (result != 0) return result;
    }
    if (fixed) pfs->status |= 2;
    else pfs->status &= ~2;
    return 0;
}
