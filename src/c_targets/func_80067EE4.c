#include "offroad_names.h"
#include "offroad_os.h"
/* OFFROAD_TRAILING_ZERO_PADDING */
extern int __osPfsRWInode(OSPfs *pfs,
                        __OSInode *inode,
                        unsigned char flag, unsigned char bank);
/*
 * corrupted (pfschecker.c): counts how many inode entries point at filePage, in its
 * own bank and in banks the corrupted_init map says may refer to it (reads each
 * inode through the one-bank cache). Returns 0 or 1, or 2 if shared.
 */
int func_80067EE4(OSPfs *pfs, __OSInodeUnit filePage,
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
