#include "offroad_names.h"
/* OFFROAD_TRAILING_ZERO_PADDING */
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
} SemanticCorruptPfs;
typedef union {
    struct { unsigned char bank; unsigned char page; } fields;
    unsigned short value;
} SemanticInodeUnit;
typedef struct { SemanticInodeUnit page[128]; } SemanticCorruptInode;
typedef struct {
    SemanticCorruptInode inode;
    unsigned char bank;
    unsigned char map[256];
} SemanticCorruptCache;
extern int __osPfsRWInode(SemanticCorruptPfs *pfs,
                        SemanticCorruptInode *inode,
                        unsigned char flag, unsigned char bank);
int func_80067EE4(SemanticCorruptPfs *pfs, SemanticInodeUnit file_page,
                  SemanticCorruptCache *cache) {
    int i;
    int map_index;
    int hits;
    unsigned char bank;
    unsigned int current_bank;
    int offset;
    int result;
    hits = 0;
    result = 0;
    map_index = (file_page.fields.page / 4) +
        ((file_page.fields.bank % 8) * 32);
    for (bank = 0; bank < pfs->banks; bank++) {
        current_bank = bank;
        if (current_bank > 0) offset = 1;
        else offset = pfs->inode_start_page;
        if (current_bank == file_page.fields.bank ||
            (cache->map[map_index] & (1 << (current_bank % 8)))) {
            if (current_bank != cache->bank) {
                result = __osPfsRWInode(pfs, &cache->inode, 0, current_bank);
                if (result != 0 && result != 3) return result;
                cache->bank = bank;
            }
            for (i = offset; hits < 2 && i < 128; i++) {
                if (cache->inode.page[i].value == file_page.value) hits++;
            }
            if (hits > 1) return 2;
        }
    }
    return hits;
}
