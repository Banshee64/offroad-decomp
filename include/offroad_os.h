#ifndef OFFROAD_OS_H
#define OFFROAD_OS_H

#include "offroad_types.h"

/*
 * libultra (os 2.0I) records, with the SDK's type and field names: threads,
 * message queues, I/O messages and PI handles, the device manager, timers, the
 * SP task, controller/PIF formats, the Controller Pak file system and the VI
 * context and mode tables. The layouts match the 2.0I headers (os.h,
 * sptask.h) and the private libultra headers (controller.h, viint.h,
 * osint.h). 64-bit and signed byte fields use the plain C types so this
 * header does not depend on u64/s8 typedefs.
 */

typedef s32 OSPri;
typedef s32 OSId;
typedef u32 OSIntMask;
typedef u32 OSEvent;
typedef unsigned long long OSTime;
typedef void *OSMesg;

/* Threads (os.h). */
typedef union {
    struct {
        float f_odd;
        float f_even;
    } f;
    double d;
} __OSfp;

typedef struct {
    /* 0x000 */ unsigned long long at, v0, v1, a0, a1, a2, a3;
    /* 0x038 */ unsigned long long t0, t1, t2, t3, t4, t5, t6, t7;
    /* 0x078 */ unsigned long long s0, s1, s2, s3, s4, s5, s6, s7;
    /* 0x0B8 */ unsigned long long t8, t9, gp, sp, s8, ra;
    /* 0x0E8 */ unsigned long long lo, hi;
    /* 0x0F8 */ u32 sr, pc, cause, badvaddr, rcp;
    /* 0x10C */ u32 fpcsr;
    /* 0x110 */ __OSfp fp0, fp2, fp4, fp6, fp8, fp10, fp12, fp14;
    /* 0x150 */ __OSfp fp16, fp18, fp20, fp22, fp24, fp26, fp28, fp30;
} __OSThreadContext; /* 0x190 bytes */

typedef struct OSThread_s {
    /* 0x00 */ struct OSThread_s *next; /* run/message queue link */
    /* 0x04 */ OSPri priority;
    /* 0x08 */ struct OSThread_s **queue; /* queue the thread is on */
    /* 0x0C */ struct OSThread_s *tlnext; /* all-threads list link */
    /* 0x10 */ u16 state; /* OS_STATE_* */
    /* 0x12 */ u16 flags;
    /* 0x14 */ OSId id;
    /* 0x18 */ int fp; /* thread has used the FPU */
    /* 0x20 */ __OSThreadContext context;
} OSThread; /* 0x1B0 bytes */

/* Message queues (os.h). */
typedef struct OSMesgQueue_s {
    /* 0x00 */ OSThread *mtqueue; /* threads blocked on an empty queue */
    /* 0x04 */ OSThread *fullqueue; /* threads blocked on a full queue */
    /* 0x08 */ s32 validCount;
    /* 0x0C */ s32 first;
    /* 0x10 */ s32 msgCount;
    /* 0x14 */ OSMesg *msg;
} OSMesgQueue; /* 0x18 bytes */

/* One __osEventStateTab entry (osint.h): the queue and message an event posts. */
typedef struct {
    /* 0x00 */ OSMesgQueue *messageQueue;
    /* 0x04 */ OSMesg message;
} __OSEventState;

/* One exception vector slot (osint.h): osInitialize copies the 16-byte
 * jump stub to 0x80000000/0x80/0x100/0x180. */
typedef struct {
    /* 0x00 */ u32 inst1;
    /* 0x04 */ u32 inst2;
    /* 0x08 */ u32 inst3;
    /* 0x0C */ u32 inst4;
} __osExceptionVector;

/* PI handles and I/O messages (os.h). */
typedef struct {
    /* 0x00 */ u32 errStatus;
    /* 0x04 */ void *dramAddr;
    /* 0x08 */ void *C2Addr;
    /* 0x0C */ u32 sectorSize;
    /* 0x10 */ u32 C1ErrNum;
    /* 0x14 */ u32 C1ErrSector[4];
} __OSBlockInfo; /* 0x24 bytes */

typedef struct {
    /* 0x00 */ u32 cmdType;
    /* 0x04 */ u16 transferMode;
    /* 0x06 */ u16 blockNum;
    /* 0x08 */ s32 sectorNum;
    /* 0x0C */ u32 devAddr;
    /* 0x10 */ u32 bmCtlShadow;
    /* 0x14 */ u32 seqCtlShadow;
    /* 0x18 */ __OSBlockInfo block[2];
} __OSTranxInfo; /* 0x60 bytes */

typedef struct OSPiHandle_s {
    /* 0x00 */ struct OSPiHandle_s *next;
    /* 0x04 */ u8 type;
    /* 0x05 */ u8 latency;
    /* 0x06 */ u8 pageSize;
    /* 0x07 */ u8 relDuration;
    /* 0x08 */ u8 pulse;
    /* 0x09 */ u8 domain;
    /* 0x0C */ u32 baseAddress;
    /* 0x10 */ u32 speed;
    /* 0x14 */ __OSTranxInfo transferInfo; /* 64DD only */
} OSPiHandle; /* 0x74 bytes */

typedef struct {
    /* 0x00 */ u16 type; /* OS_MESG_TYPE_* */
    /* 0x02 */ u8 pri;
    /* 0x03 */ u8 status;
    /* 0x04 */ OSMesgQueue *retQueue;
} OSIoMesgHdr;

typedef struct {
    /* 0x00 */ OSIoMesgHdr hdr;
    /* 0x08 */ void *dramAddr;
    /* 0x0C */ u32 devAddr;
    /* 0x10 */ u32 size;
    /* 0x14 */ OSPiHandle *piHandle;
} OSIoMesg; /* 0x18 bytes */

/* Device manager (PI and VI managers). */
typedef struct {
    /* 0x00 */ s32 active;
    /* 0x04 */ OSThread *thread;
    /* 0x08 */ OSMesgQueue *cmdQueue;
    /* 0x0C */ OSMesgQueue *evtQueue;
    /* 0x10 */ OSMesgQueue *acsQueue;
    /* 0x14 */ s32 (*dma)(s32, u32, void *, u32);
    /* 0x18 */ s32 (*edma)(OSPiHandle *, s32, u32, void *, u32);
} OSDevMgr; /* 0x1C bytes */

/* Timers (os.h). */
typedef struct OSTimer_s {
    /* 0x00 */ struct OSTimer_s *next;
    /* 0x04 */ struct OSTimer_s *prev;
    /* 0x08 */ OSTime interval;
    /* 0x10 */ OSTime value; /* time left before the timer fires */
    /* 0x18 */ OSMesgQueue *mq;
    /* 0x1C */ OSMesg msg;
} OSTimer; /* 0x20 bytes */

/* SP task (sptask.h). */
typedef struct {
    /* 0x00 */ u32 type;
    /* 0x04 */ u32 flags;
    /* 0x08 */ unsigned long long *ucode_boot;
    /* 0x0C */ u32 ucode_boot_size;
    /* 0x10 */ unsigned long long *ucode;
    /* 0x14 */ u32 ucode_size;
    /* 0x18 */ unsigned long long *ucode_data;
    /* 0x1C */ u32 ucode_data_size;
    /* 0x20 */ unsigned long long *dram_stack;
    /* 0x24 */ u32 dram_stack_size;
    /* 0x28 */ unsigned long long *output_buff;
    /* 0x2C */ unsigned long long *output_buff_size;
    /* 0x30 */ unsigned long long *data_ptr;
    /* 0x34 */ u32 data_size;
    /* 0x38 */ unsigned long long *yield_data_ptr;
    /* 0x3C */ u32 yield_data_size;
} OSTask_t; /* 0x40 bytes */

typedef union {
    OSTask_t t;
    long long force_structure_alignment;
} OSTask;

/* Controllers (os.h). */
typedef struct {
    /* 0x00 */ u16 type; /* CONT_TYPE_* */
    /* 0x02 */ u8 status; /* CONT_CARD_ON ... */
    /* 0x03 */ u8 errno;
} OSContStatus;

typedef struct {
    /* 0x00 */ u16 button;
    /* 0x02 */ signed char stick_x;
    /* 0x03 */ signed char stick_y;
    /* 0x04 */ u8 errno;
} OSContPad; /* 6 bytes */

/* PIF RAM and the joybus command formats (controller.h). */
typedef struct {
    /* 0x00 */ u32 ramarray[15];
    /* 0x3C */ u32 pifstatus;
} OSPifRam; /* 0x40 bytes */

/* CONT_CMD_READ_BUTTON */
typedef struct {
    /* 0x00 */ u8 dummy;
    /* 0x01 */ u8 txsize;
    /* 0x02 */ u8 rxsize;
    /* 0x03 */ u8 cmd;
    /* 0x04 */ u16 button;
    /* 0x06 */ signed char stick_x;
    /* 0x07 */ signed char stick_y;
} __OSContReadFormat;

/* CONT_CMD_REQUEST_STATUS / CONT_CMD_RESET */
typedef struct {
    /* 0x00 */ u8 dummy;
    /* 0x01 */ u8 txsize;
    /* 0x02 */ u8 rxsize;
    /* 0x03 */ u8 cmd;
    /* 0x04 */ u8 typeh;
    /* 0x05 */ u8 typel;
    /* 0x06 */ u8 status;
    /* 0x07 */ u8 dummy1;
} __OSContRequesFormat;

/* CONT_CMD_READ_MEMPACK / CONT_CMD_WRITE_MEMPACK */
typedef struct {
    /* 0x00 */ u8 dummy;
    /* 0x01 */ u8 txsize;
    /* 0x02 */ u8 rxsize;
    /* 0x03 */ u8 cmd;
    /* 0x04 */ u16 address; /* 11-bit block address << 5 | address CRC */
    /* 0x06 */ u8 data[32];
    /* 0x26 */ u8 datacrc;
} __OSContRamReadFormat; /* 0x28 bytes */

/* Controller Pak file system (os.h, controller.h). */
typedef struct {
    /* 0x00 */ int status; /* PFS_INITIALIZED ... */
    /* 0x04 */ OSMesgQueue *queue;
    /* 0x08 */ int channel;
    /* 0x0C */ u8 id[32];
    /* 0x2C */ u8 label[32];
    /* 0x4C */ int version;
    /* 0x50 */ int dir_size;
    /* 0x54 */ int inode_table; /* block location */
    /* 0x58 */ int minode_table; /* mirror of inode_table */
    /* 0x5C */ int dir_table; /* block location */
    /* 0x60 */ int inode_start_page;
    /* 0x64 */ u8 banks;
    /* 0x65 */ u8 activebank;
} OSPfs; /* 0x68 bytes */

typedef struct {
    /* 0x00 */ u32 file_size;
    /* 0x04 */ u32 game_code;
    /* 0x08 */ u16 company_code;
    /* 0x0A */ char ext_name[4];
    /* 0x0E */ char game_name[16];
} OSPfsState; /* 0x20 bytes */

/* One inode entry: the next page of a file (bank, page), or 1 = last page,
 * 3 = free. */
typedef union {
    struct {
        /* 0x00 */ u8 bank;
        /* 0x01 */ u8 page;
    } inode_t;
    u16 ipage;
} __OSInodeUnit;

typedef struct {
    /* 0x000 */ __OSInodeUnit inode_page[128];
} __OSInode; /* 0x100 bytes */

typedef struct {
    /* 0x00 */ u32 repaired;
    /* 0x04 */ u32 random;
    /* 0x08 */ unsigned long long serial_mid;
    /* 0x10 */ unsigned long long serial_low;
    /* 0x18 */ u16 deviceid;
    /* 0x1A */ u8 banks;
    /* 0x1B */ u8 version;
    /* 0x1C */ u16 checksum;
    /* 0x1E */ u16 inverted_checksum;
} __OSPackId; /* 0x20 bytes */

typedef struct {
    /* 0x00 */ u32 game_code;
    /* 0x04 */ u16 company_code;
    /* 0x06 */ __OSInodeUnit start_page;
    /* 0x08 */ u8 status;
    /* 0x09 */ u8 reserved;
    /* 0x0A */ u16 data_sum;
    /* 0x0C */ u8 ext_name[4];
    /* 0x10 */ u8 game_name[16];
} __OSDir; /* 0x20 bytes */

/* __osPfsInodeCache: the last inode read and which bank it came from. */
typedef struct {
    /* 0x000 */ __OSInode inode;
    /* 0x100 */ u8 bank;
    /* 0x101 */ u8 map[256];
} __OSInodeCache;

/* VI (os.h, viint.h). The mode tables osViMode* are OSViMode records. */
typedef struct {
    /* 0x00 */ u32 ctrl;
    /* 0x04 */ u32 width;
    /* 0x08 */ u32 burst;
    /* 0x0C */ u32 vSync;
    /* 0x10 */ u32 hSync;
    /* 0x14 */ u32 leap;
    /* 0x18 */ u32 hStart;
    /* 0x1C */ u32 xScale;
    /* 0x20 */ u32 vCurrent;
} OSViCommonRegs;

typedef struct {
    /* 0x00 */ u32 origin;
    /* 0x04 */ u32 yScale;
    /* 0x08 */ u32 vStart;
    /* 0x0C */ u32 vBurst;
    /* 0x10 */ u32 vIntr;
} OSViFieldRegs;

typedef struct {
    /* 0x00 */ u8 type; /* OS_VI_* */
    /* 0x04 */ OSViCommonRegs comRegs;
    /* 0x28 */ OSViFieldRegs fldRegs[2];
} OSViMode; /* 0x50 bytes */

typedef struct {
    /* 0x00 */ float factor;
    /* 0x04 */ u16 offset;
    /* 0x08 */ u32 scale;
} __OSViScale;

/* One of the two VI contexts (__osViCurr = D_80085E10, __osViNext = D_80085E14). */
typedef struct {
    /* 0x00 */ u16 state; /* VI_STATE_* */
    /* 0x02 */ u16 retraceCount;
    /* 0x04 */ void *framep;
    /* 0x08 */ OSViMode *modep;
    /* 0x0C */ u32 control;
    /* 0x10 */ OSMesgQueue *msgq;
    /* 0x14 */ OSMesg msg;
    /* 0x18 */ __OSViScale x;
    /* 0x24 */ __OSViScale y;
} __OSViContext; /* 0x30 bytes */

#endif
