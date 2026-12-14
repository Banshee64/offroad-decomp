#include "offroad_names.h"
#include "offroad_os.h"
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
