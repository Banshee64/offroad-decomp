/* libultra: osPfsReadWriteFile. One retail object (pfsreadwritefile.o in the SDK archive). */
/* module: 0x8005F540 0x8005F960 */
#include "offroad_names.h"
#include "offroad_os.h"

extern int __osCheckId(OSPfs *pfs);
extern int __osPfsSelectBank(OSPfs *pfs);
extern int __osPfsRWInode(OSPfs *pfs,
                        __OSInode *inode,
                        unsigned char flag, unsigned char bank);
extern int __osContRamRead(void *queue, int channel, unsigned short address,
                        unsigned char *buffer);
extern int __osContRamWrite(void *queue, int channel, unsigned short address,
                        unsigned char *buffer, int force);
/* osPfsReadWriteFile (below) reads or writes a file's 32-byte blocks,
 * following its inode page chain; this helper steps to the next page. */
static __inline int semantic_get_next_page(OSPfs *pfs,
                                  unsigned char *bank,
                                  __OSInode *inode,
                                  __OSInodeUnit *page) {
    int result;
    if (page->inode_t.bank != *bank) {
        *bank = page->inode_t.bank;
        result = __osPfsRWInode(pfs, inode, 0, *bank);
        if (result != 0) return result;
    }
    *page = inode->inode_page[page->inode_t.page];
    if (page->ipage < pfs->inode_start_page ||
        page->inode_t.bank >= pfs->banks || page->inode_t.page <= 0 ||
        page->inode_t.page >= 128) {
        if (page->ipage == 1) return 5;
        return 3;
    }
    return 0;
}
int osPfsReadWriteFile(OSPfs *pfs, int file_number,
                  unsigned char flag, int offset, int size_in_bytes,
                  unsigned char *data_buffer) {
    int result;
    __OSDir directory;
    __OSInode inode;
    __OSInodeUnit current_page;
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
    if (directory.start_page.ipage < pfs->inode_start_page ||
        directory.start_page.inode_t.bank >= pfs->banks ||
        directory.start_page.inode_t.page <= 0 ||
        directory.start_page.inode_t.page >= 128) {
        if (directory.start_page.ipage == 1) return 5;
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
        if (pfs->activebank != current_page.inode_t.bank) {
            pfs->activebank = current_page.inode_t.bank;
            result = __osPfsSelectBank(pfs);
            if (result != 0) return result;
        }
        block_number = current_page.inode_t.page * 8 + current_block;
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
