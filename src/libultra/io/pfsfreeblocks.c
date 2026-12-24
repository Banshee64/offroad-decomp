/* libultra: osPfsFreeBlocks. One retail object (pfsfreeblocks.o in the SDK archive). */
/* module: 0x8005FD30 0x8005FE40 */
#include "offroad_names.h"
#include "offroad_os.h"

extern int __osCheckId(OSPfs *pfs);
extern int __osPfsRWInode(OSPfs *pfs, __OSInode *inode,
                        unsigned char flag, unsigned char bank);
/* osPfsFreeBlocks: count free pages in every bank's inode, in bytes. */
int osPfsFreeBlocks(OSPfs *pfs, int *bytes_unused) {
    int i;
    int pages;
    __OSInode inode;
    int result;
    unsigned char bank;
    int offset;
    pages = 0;
    if ((pfs->status & 1) == 0) return 5;
    result = __osCheckId(pfs);
    if (result == 2) return result;
    for (bank = 0; bank < pfs->banks; bank++) {
        result = __osPfsRWInode(pfs, &inode, 0, bank);
        if (result != 0) return result;
        if (bank > 0) offset = 1;
        else offset = pfs->inode_start_page;
        for (i = offset; i < 128; i++) {
            if (inode.inode_page[i].ipage == 3) pages++;
        }
    }
    *bytes_unused = pages * 256;
    return 0;
}
