#include "offroad_names.h"
#include "offroad_os.h"
/* OFFROAD_TRAILING_ZERO_PADDING */
extern int __osPfsRWInode(OSPfs *pfs,
                        __OSInode *inode,
                        unsigned char flag, unsigned char bank);
int func_80067EE4(OSPfs *pfs, __OSInodeUnit file_page,
                  __OSInodeCache *cache) {
    int i;
    int map_index;
    int hits;
    unsigned char bank;
    unsigned int current_bank;
    int offset;
    int result;
    hits = 0;
    result = 0;
    map_index = (file_page.inode_t.page / 4) +
        ((file_page.inode_t.bank % 8) * 32);
    for (bank = 0; bank < pfs->banks; bank++) {
        current_bank = bank;
        if (current_bank > 0) offset = 1;
        else offset = pfs->inode_start_page;
        if (current_bank == file_page.inode_t.bank ||
            (cache->map[map_index] & (1 << (current_bank % 8)))) {
            if (current_bank != cache->bank) {
                result = __osPfsRWInode(pfs, &cache->inode, 0, current_bank);
                if (result != 0 && result != 3) return result;
                cache->bank = bank;
            }
            for (i = offset; hits < 2 && i < 128; i++) {
                if (cache->inode.inode_page[i].ipage == file_page.ipage) hits++;
            }
            if (hits > 1) return 2;
        }
    }
    return hits;
}
