#include "offroad_names.h"
#include "offroad_os.h"
extern int __osPfsRWInode(OSPfs *pfs, __OSInode *inode,
                        unsigned char flag, unsigned char bank);
int corrupted_init(OSPfs *pfs, __OSInodeCache *cache) {
    int i;
    int map_index;
    unsigned char bank;
    unsigned int current_bank;
    int offset;
    unsigned int bank_shift;
    unsigned int comparison_bank;
    __OSInodeUnit target_page;
    __OSInode inode;
    int result;
    for (i = 0; i < 256; i++) cache->map[i] = 0;
    cache->bank = 0xff;
    for (bank = 0; bank < pfs->banks; bank++) {
        current_bank = bank;
        if (current_bank > 0) offset = 1;
        else offset = pfs->inode_start_page;
        result = __osPfsRWInode(pfs, &inode, 0, current_bank);
        if (result != 0 && result != 3) return result;
        i = offset;
        if (i < 128) {
            bank_shift = current_bank % 8;
            comparison_bank = current_bank;
            for (; i < 128; i++) {
                target_page = inode.inode_page[i];
                if (target_page.ipage >= pfs->inode_start_page &&
                    target_page.inode_t.bank != comparison_bank) {
                    map_index = (target_page.inode_t.page / 4) +
                        ((target_page.inode_t.bank % 8) * 32);
                    cache->map[map_index] |= 1 << bank_shift;
                }
            }
        }
    }
    return 0;
}
