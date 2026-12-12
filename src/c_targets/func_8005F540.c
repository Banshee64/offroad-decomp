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
} SemanticReadWritePfs;
typedef union {
    unsigned short value;
    struct { unsigned char bank; unsigned char page; } fields;
} SemanticReadWritePage;
typedef struct { SemanticReadWritePage page[128]; } SemanticReadWriteInode;
typedef struct {
    unsigned int game_code;
    unsigned short company_code;
    SemanticReadWritePage start_page;
    unsigned char status;
    unsigned char reserved;
    unsigned short data_sum;
    unsigned char ext_name[4];
    unsigned char game_name[16];
} SemanticReadWriteDir;
extern int __osCheckId(SemanticReadWritePfs *pfs);
extern int __osPfsSelectBank(SemanticReadWritePfs *pfs);
extern int __osPfsRWInode(SemanticReadWritePfs *pfs,
                        SemanticReadWriteInode *inode,
                        unsigned char flag, unsigned char bank);
extern int __osContRamRead(void *queue, int channel, unsigned short address,
                        unsigned char *buffer);
extern int __osContRamWrite(void *queue, int channel, unsigned short address,
                        unsigned char *buffer, int force);
static __inline int semantic_get_next_page(SemanticReadWritePfs *pfs,
                                  unsigned char *bank,
                                  SemanticReadWriteInode *inode,
                                  SemanticReadWritePage *page) {
    int result;
    if (page->fields.bank != *bank) {
        *bank = page->fields.bank;
        result = __osPfsRWInode(pfs, inode, 0, *bank);
        if (result != 0) return result;
    }
    *page = inode->page[page->fields.page];
    if (page->value < pfs->inode_start_page ||
        page->fields.bank >= pfs->banks || page->fields.page <= 0 ||
        page->fields.page >= 128) {
        if (page->value == 1) return 5;
        return 3;
    }
    return 0;
}
int osPfsReadWriteFile(SemanticReadWritePfs *pfs, int file_number,
                  unsigned char flag, int offset, int size_in_bytes,
                  unsigned char *data_buffer) {
    int result;
    SemanticReadWriteDir directory;
    SemanticReadWriteInode inode;
    SemanticReadWritePage current_page;
    int current_block;
    int size_in_blocks;
    unsigned char *buffer;
    unsigned char bank;
    unsigned short block_number;
    if (file_number >= pfs->dir_size || file_number < 0) return 5;
    if (size_in_bytes <= 0 || (size_in_bytes & 31) != 0) return 5;
    if (offset < 0 || (offset & 31) != 0) return 5;
    if ((pfs->status & 1) == 0) return 5;
    result = __osCheckId(pfs);
    if (result == 2) return result;
    if (pfs->activebank != 0) {
        pfs->activebank = 0;
        result = __osPfsSelectBank(pfs);
        if (result != 0) return result;
    }
    result = __osContRamRead(pfs->queue, pfs->channel,
        pfs->dir_table + file_number, (unsigned char *)&directory);
    if (result != 0) return result;
    if (directory.start_page.value < pfs->inode_start_page ||
        directory.start_page.fields.bank >= pfs->banks ||
        directory.start_page.fields.page <= 0 ||
        directory.start_page.fields.page >= 128) {
        if (directory.start_page.value == 1) return 5;
        return 3;
    }
    if (flag == 0 && (directory.status & 2) == 0) return 6;
    bank = -1;
    current_block = offset / 32;
    current_page = directory.start_page;
    while (current_block >= 8) {
        result = semantic_get_next_page(pfs, &bank, &inode, &current_page);
        if (result != 0) return result;
        current_block -= 8;
    }
    size_in_blocks = size_in_bytes / 32;
    buffer = data_buffer;
    while (size_in_blocks > 0) {
        if (current_block == 8) {
            result = semantic_get_next_page(pfs, &bank, &inode,
                                            &current_page);
            if (result != 0) return result;
            current_block = 0;
        }
        if (pfs->activebank != current_page.fields.bank) {
            pfs->activebank = current_page.fields.bank;
            result = __osPfsSelectBank(pfs);
            if (result != 0) return result;
        }
        block_number = current_page.fields.page * 8 + current_block;
        if (flag == 0)
            result = __osContRamRead(pfs->queue, pfs->channel, block_number,
                                   buffer);
        else
            result = __osContRamWrite(pfs->queue, pfs->channel, block_number,
                                   buffer, 0);
        if (result != 0) return result;
        buffer += 32;
        current_block++;
        size_in_blocks--;
    }
    if (flag == 1 && (directory.status & 2) == 0) {
        directory.status |= 2;
        pfs->activebank = 0;
        result = __osPfsSelectBank(pfs);
        if (result != 0) return result;
        result = __osContRamWrite(pfs->queue, pfs->channel,
            pfs->dir_table + file_number, (unsigned char *)&directory, 0);
        if (result != 0) return result;
    }
    return 0;
}
