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
int osPfsChecker(OSPfs *pfs) {
    int i;
    int result;
    __OSInodeUnit next_page;
    __OSInode checked_inode;
    __OSInode temporary_inode;
    __OSDir directory;
    __OSInodeUnit file_next_node[16];
    __OSInodeCache cache;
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
            while (next_page.ipage >= pfs->inode_start_page &&
                   next_page.inode_t.bank < pfs->banks &&
                   next_page.inode_t.page > 0 &&
                   next_page.inode_t.page < 128) {
                if (bank != next_page.inode_t.bank) {
                    bank = next_page.inode_t.bank;
                    result = __osPfsRWInode(pfs, &temporary_inode, 0, bank);
                    if (result != 0 && result != 3) return result;
                }
                current_corruption =
                    func_80067EE4(pfs, next_page, &cache) -
                    previous_corruption;
                if (current_corruption != 0) break;
                previous_corruption = 1;
                next_page = temporary_inode.inode_page[next_page.inode_t.page];
            }
            if (current_corruption == 0 && next_page.ipage == 1) continue;
            directory.company_code = 0;
            directory.game_code = 0;
            directory.start_page.ipage = 0;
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
            directory.start_page.ipage = 0;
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
            directory.start_page.ipage >=
                *(unsigned short *)((unsigned char *)&pfs->inode_start_page + 2)) {
            file_next_node[i].ipage = directory.start_page.ipage;
        } else {
            file_next_node[i].ipage = 0;
        }
    }
    for (bank = 0; bank < pfs->banks; bank++) {
        result = __osPfsRWInode(pfs, &temporary_inode, 0, bank);
        if (result != 0 && result != 3) return result;
        if (bank > 0) offset = 1;
        else offset = pfs->inode_start_page;
        for (i = 0; i < offset; i++)
            checked_inode.inode_page[i].ipage = temporary_inode.inode_page[i].ipage;
        for (; i < 128; i++) checked_inode.inode_page[i].ipage = 3;
        for (i = 0; i < pfs->dir_size; i++) {
            while (file_next_node[i].inode_t.bank == bank &&
                   file_next_node[i].ipage >=
                       *(unsigned short *)((unsigned char *)&pfs->inode_start_page + 2)) {
                unsigned char page = file_next_node[i].inode_t.page;
                file_next_node[i] = checked_inode.inode_page[page] =
                    temporary_inode.inode_page[page];
            }
        }
        result = __osPfsRWInode(pfs, &checked_inode, 1, bank);
        if (result != 0) return result;
    }
    if (fixed) pfs->status |= 2;
    else pfs->status &= ~2;
    return 0;
}
