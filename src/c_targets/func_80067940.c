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
} SemanticCheckerPfs;
typedef union {
    unsigned short value;
    struct { unsigned char bank; unsigned char page; } fields;
} SemanticCheckerPage;
typedef struct { SemanticCheckerPage page[128]; } SemanticCheckerInode;
typedef struct {
    unsigned int game_code;
    unsigned short company_code;
    SemanticCheckerPage start_page;
    unsigned char status;
    unsigned char reserved;
    unsigned short data_sum;
    unsigned char ext_name[4];
    unsigned char game_name[16];
} SemanticCheckerDir;
typedef struct {
    SemanticCheckerInode inode;
    unsigned char bank;
    unsigned char map[256];
} SemanticCheckerCache;
extern int __osCheckId(SemanticCheckerPfs *pfs);
extern int __osGetId(SemanticCheckerPfs *pfs);
extern int corrupted_init(SemanticCheckerPfs *pfs,
                        SemanticCheckerCache *cache);
extern int func_80067EE4(SemanticCheckerPfs *pfs,
                        SemanticCheckerPage file_page,
                        SemanticCheckerCache *cache);
extern int __osContRamRead(void *queue, int channel, unsigned short address,
                        unsigned char *buffer);
extern int __osContRamWrite(void *queue, int channel, unsigned short address,
                        unsigned char *buffer, int force);
extern int __osPfsRWInode(SemanticCheckerPfs *pfs,
                        SemanticCheckerInode *inode,
                        unsigned char flag, unsigned char bank);
extern int __osPfsSelectBank(SemanticCheckerPfs *pfs);
int osPfsChecker(SemanticCheckerPfs *pfs) {
    int i;
    int result;
    SemanticCheckerPage next_page;
    SemanticCheckerInode checked_inode;
    SemanticCheckerInode temporary_inode;
    SemanticCheckerDir directory;
    SemanticCheckerPage file_next_node[16];
    SemanticCheckerCache cache;
    int fixed;
    unsigned char bank;
    int current_corruption;
    int previous_corruption;
    int offset;
    fixed = 0;
    result = __osCheckId(pfs);
    if (result == 2) result = __osGetId(pfs);
    if (result != 0) return result;
    result = corrupted_init(pfs, &cache);
    if (result != 0) return result;
    for (i = 0; i < pfs->dir_size; i++) {
        result = __osContRamRead(pfs->queue, pfs->channel,
            pfs->dir_table + i, (unsigned char *)&directory);
        if (result != 0) return result;
        if (directory.company_code != 0 && directory.game_code != 0) {
            next_page = directory.start_page;
            current_corruption = 0;
            previous_corruption = 0;
            bank = 0xff;
            while (next_page.value >= pfs->inode_start_page &&
                   next_page.fields.bank < pfs->banks &&
                   next_page.fields.page > 0 &&
                   next_page.fields.page < 128) {
                if (bank != next_page.fields.bank) {
                    bank = next_page.fields.bank;
                    result = __osPfsRWInode(pfs, &temporary_inode, 0, bank);
                    if (result != 0 && result != 3) return result;
                }
                current_corruption =
                    func_80067EE4(pfs, next_page, &cache) -
                    previous_corruption;
                if (current_corruption != 0) break;
                previous_corruption = 1;
                next_page = temporary_inode.page[next_page.fields.page];
            }
            if (current_corruption == 0 && next_page.value == 1) continue;
            directory.company_code = 0;
            directory.game_code = 0;
            directory.start_page.value = 0;
            directory.status = 0;
            directory.data_sum = 0;
            if (pfs->activebank != 0) {
                pfs->activebank = 0;
                result = __osPfsSelectBank(pfs);
                if (result != 0) return result;
            }
            result = __osContRamWrite(pfs->queue, pfs->channel,
                pfs->dir_table + i, (unsigned char *)&directory, 0);
            if (result != 0) return result;
            fixed++;
        } else {
            if (directory.company_code == 0 && directory.game_code == 0)
                continue;
            directory.company_code = 0;
            directory.game_code = 0;
            directory.start_page.value = 0;
            directory.status = 0;
            directory.data_sum = 0;
            if (pfs->activebank != 0) {
                pfs->activebank = 0;
                result = __osPfsSelectBank(pfs);
                if (result != 0) return result;
            }
            result = __osContRamWrite(pfs->queue, pfs->channel,
                pfs->dir_table + i, (unsigned char *)&directory, 0);
            if (result != 0) return result;
            fixed++;
        }
    }
    for (i = 0; i < pfs->dir_size; i++) {
        result = __osContRamRead(pfs->queue, pfs->channel,
            pfs->dir_table + i, (unsigned char *)&directory);
        if (result != 0) return result;
        if (directory.company_code != 0 && directory.game_code != 0 &&
            directory.start_page.value >=
                *(unsigned short *)((unsigned char *)&pfs->inode_start_page + 2)) {
            file_next_node[i].value = directory.start_page.value;
        } else {
            file_next_node[i].value = 0;
        }
    }
    for (bank = 0; bank < pfs->banks; bank++) {
        result = __osPfsRWInode(pfs, &temporary_inode, 0, bank);
        if (result != 0 && result != 3) return result;
        if (bank > 0) offset = 1;
        else offset = pfs->inode_start_page;
        for (i = 0; i < offset; i++)
            checked_inode.page[i].value = temporary_inode.page[i].value;
        for (; i < 128; i++) checked_inode.page[i].value = 3;
        for (i = 0; i < pfs->dir_size; i++) {
            while (file_next_node[i].fields.bank == bank &&
                   file_next_node[i].value >=
                       *(unsigned short *)((unsigned char *)&pfs->inode_start_page + 2)) {
                unsigned char page = file_next_node[i].fields.page;
                file_next_node[i] = checked_inode.page[page] =
                    temporary_inode.page[page];
            }
        }
        result = __osPfsRWInode(pfs, &checked_inode, 1, bank);
        if (result != 0) return result;
    }
    if (fixed) pfs->status |= 2;
    else pfs->status &= ~2;
    return 0;
}
