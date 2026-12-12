#include "offroad_names.h"
typedef struct {
    int status;
    void *queue;
    int channel;
    unsigned char id[32];
    unsigned char label[32];
    int version;
    int dir_size;
    int inode_table;
    int minode_table;
    int dir_table;
    int inode_start_page;
    unsigned char banks;
    unsigned char activebank;
} SemanticCachePfs;
typedef union {
    struct { unsigned char bank; unsigned char page; } fields;
    unsigned short value;
} SemanticCachePage;
typedef struct { SemanticCachePage page[128]; } SemanticCacheInode;
typedef struct {
    SemanticCacheInode inode;
    unsigned char bank;
    unsigned char map[256];
} SemanticInodeCache;
extern int __osPfsRWInode(SemanticCachePfs *pfs, SemanticCacheInode *inode,
                        unsigned char flag, unsigned char bank);
int corrupted_init(SemanticCachePfs *pfs, SemanticInodeCache *cache) {
    int i;
    int map_index;
    unsigned char bank;
    unsigned int current_bank;
    int offset;
    unsigned int bank_shift;
    unsigned int comparison_bank;
    SemanticCachePage target_page;
    SemanticCacheInode inode;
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
                target_page = inode.page[i];
                if (target_page.value >= pfs->inode_start_page &&
                    target_page.fields.bank != comparison_bank) {
                    map_index = (target_page.fields.page / 4) +
                        ((target_page.fields.bank % 8) * 32);
                    cache->map[map_index] |= 1 << bank_shift;
                }
            }
        }
    }
    return 0;
}
