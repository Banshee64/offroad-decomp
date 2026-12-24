/* libultra: osPfsChecker, corrupted_init, corrupted. One retail object (pfschecker.o in the SDK archive). */
/* module: 0x80067940 0x80068050 */
#include "offroad_names.h"
#include "offroad_os.h"

extern int __osCheckId(OSPfs *pfs);
extern int __osGetId(OSPfs *pfs);
extern int corrupted_init(OSPfs *pfs,
                        __OSInodeCache *cache);
extern int corrupted(OSPfs *pfs,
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
 * page chains are broken or shared with another file (corrupted, the SDK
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
                    corrupted(pfs, nextPage, &cache) -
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

extern int __osPfsRWInode(OSPfs *pfs, __OSInode *inode,
                        unsigned char flag, unsigned char bank);
/*
 * corrupted_init: builds the cross-bank map for osPfsChecker: for each bank's inode,
 * sets bit (bank % 8) of cache->map[page / 4 + (page bank % 8) * 32] for every
 * entry that points into another bank.
 */
int corrupted_init(OSPfs *pfs, __OSInodeCache *cache) {
    int i;
    int mapIndex;
    unsigned char bank;
    unsigned int curBank;
    int offset;
    unsigned int bankBit;
    unsigned int ownBank;
    __OSInodeUnit page;
    __OSInode inode;
    int result;
    for (i = 0; i < 256; i++) cache->map[i] = 0;
    cache->bank = 0xff;
    for (bank = 0; bank < pfs->banks; bank++) {
        curBank = bank;
        if (curBank > 0) offset = 1;
        else offset = pfs->inode_start_page;
        result = __osPfsRWInode(pfs, &inode, 0, curBank);
        if (result != 0 && result != 3) return result;
        i = offset;
        if (i < 128) {
            bankBit = curBank % 8;
            ownBank = curBank;
            for (; i < 128; i++) {
                page = inode.inode_page[i];
                if (page.ipage >= pfs->inode_start_page &&
                    page.inode_t.bank != ownBank) {
                    mapIndex = (page.inode_t.page / 4) +
                        ((page.inode_t.bank % 8) * 32);
                    cache->map[mapIndex] |= 1 << bankBit;
                }
            }
        }
    }
    return 0;
}

extern int __osPfsRWInode(OSPfs *pfs,
                        __OSInode *inode,
                        unsigned char flag, unsigned char bank);
/*
 * corrupted (pfschecker.c): counts how many inode entries point at filePage, in its
 * own bank and in banks the corrupted_init map says may refer to it (reads each
 * inode through the one-bank cache). Returns 0 or 1, or 2 if shared.
 */
int corrupted(OSPfs *pfs, __OSInodeUnit filePage,
                  __OSInodeCache *cache) {
    int i;
    int mapIndex;
    int hits;
    unsigned char bank;
    unsigned int curBank;
    int offset;
    int result;
    hits = 0;
    result = 0;
    mapIndex = (filePage.inode_t.page / 4) +
        ((filePage.inode_t.bank % 8) * 32);
    for (bank = 0; bank < pfs->banks; bank++) {
        curBank = bank;
        if (curBank > 0) offset = 1;
        else offset = pfs->inode_start_page;
        if (curBank == filePage.inode_t.bank ||
            (cache->map[mapIndex] & (1 << (curBank % 8)))) {
            if (curBank != cache->bank) {
                result = __osPfsRWInode(pfs, &cache->inode, 0, curBank);
                if (result != 0 && result != 3) return result;
                cache->bank = bank;
            }
            for (i = offset; hits < 2 && i < 128; i++) {
                if (cache->inode.inode_page[i].ipage == filePage.ipage) hits++;
            }
            if (hits > 1) return 2;
        }
    }
    return hits;
}
