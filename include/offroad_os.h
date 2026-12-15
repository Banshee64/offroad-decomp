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

/* KSEG0 address to physical (os.h). */
#define OS_K0_TO_PHYSICAL(x) ((u32)((char *)(x) - 0x80000000)) /* KSEG0 address to physical */

/* Game-side system code (0x80046D4C, 0x8004D1A0-0x800501A0). */
/* Controllers, Controller Pak and Rumble Pak. */
extern OSMesgQueue gSiQueue; /* SI events: controllers, paks, rumble */
extern OSMesg gSiMesgs[]; /* gSiQueue's message buffer (2) */
extern u8 gContPattern; /* osContInit's bit pattern of present controllers */
extern OSContStatus gContStatus[];
extern OSContPad gContPads[]; /* osContGetReadData's output; errno 4 or 8: no controller */ /* per port (4): filled by osContInit / osContGetQuery */
extern OSPfs gPakFs[]; /* per port (2): Controller Pak file system */
extern s32 gPakReady[]; /* per port (2): osPfsInitPak succeeded */
extern s32 gRumblePresent[]; /* per port (2): osMotorInit succeeded (Rumble Pak) */
extern OSPfs gRumbleFs[]; /* per port (2): the Rumble Pak (osMotor*) file system */
extern s32 PadStartRead(void);
extern u32 PadRead(u32 *second); /* returns pad 0's buttons, stores pad 1's */
extern s32 PadHasNoPak(); /* (s32 index); no prototype: PakCheckNoPak calls it without an argument, as in retail */
extern s32 PakFindFile(OSPfs *pfs, u32 companyCode, u32 gameCode, u8 *gameName, u8 *extName, s32 *fileNo);
extern s32 PakAllocateFile(OSPfs *pfs, u32 companyCode, u32 gameCode, u8 *gameName, u8 *extName, s32 *fileNo);
extern s32 PakInit(OSPfs *pfs, u32 channel);
extern s32 PakRepairId(OSPfs *pfs);
extern s32 PakReadNote(OSPfs *pfs, s32 *fileNo, void *buffer); /* 0x800 bytes */
extern s32 PakWriteNote(OSPfs *pfs, s32 *fileNo, void *buffer); /* 0x800 bytes */
extern void PakSaveClear(u32 *block); /* the 0x800-byte save block */
extern s32 RumbleInit(OSPfs *pfs, u32 channel);
extern void RumbleStart(u32 port, s16 priority, s16 duration, s16 onTime, u16 offTime, u16 onStep, u16 offStep, u16 onRepeat, u16 offRepeat);
extern void RumbleStop(s32 port);
/* Assets and DMA. */
extern AssetEntry *gAssetTable;
extern u32 gAssetLastIndex; /* AssetLoad rejects higher indexes */
extern void AssetTableSet(AssetEntry *table, u32 lastIndex);
extern s32 AssetLoad(u32 index, u32 destination); /* destination 0: the entry's own ram address */
extern s32 DmaRead(u32 romAddr, u32 dramAddr, s32 size, u32 flags); /* flag 0x20: do not wait */
extern volatile OffroadDmaRequest *volatile gDmaCurrent; /* request being transferred, 0 when idle */
extern s32 gDmaStopped; /* set at pre-NMI: DmaStart stops starting transfers */
/* Video, frames and RSP tasks. */
extern s32 FrameCountersReset(void); /* returns 0 */
extern s32 GfxWaitIdle(s32 unused); /* callers pass 0; returns 0 */
extern void VideoSetTickCallback(void (*callback)(void));
extern void (*gTickCallback)(void); /* run each retrace (NTSC/MPAL) or PAL timer tick */
extern u32 gViSavedVStart; /* PAL vStart saved before the pre-NMI patch; the DMA thread stack ends at it */
extern s16 gAudioTaskRunning; /* the audio task is on the RSP */
extern OffroadOSTask gGfxTask; /* filled by GfxPrepareTask */
/* A display-list buffer slot (gGfxLists). free is volatile: VideoInit and
 * VideoOnSpDone store it in order with the scheduler words. */
typedef struct GfxListSlot {
    /* 0x00 */ u32 start; /* list buffer address */
    /* 0x04 */ u32 unk04;
    /* 0x08 */ u32 length; /* bytes used (GfxEndList) */
    /* 0x0C */ volatile u32 free; /* 1: the buffer may be claimed (GfxBeginList) */
    /* 0x10 */ u32 parity; /* gFrameParity of the frame that claimed it */
} GfxListSlot; /* 0x14 bytes */
extern GfxListSlot gGfxLists[]; /* two slots */
/* A framebuffer (gFramebuffers): its address and whether it may be drawn
 * into; the VI handler sets free, VideoStartNextTask claims it. */
typedef struct Framebuffer {
    /* 0x00 */ u32 address;
    /* 0x04 */ volatile u32 free;
} Framebuffer;
extern Framebuffer gFramebuffers[]; /* two; gFramebuffers[0].free and [1].address are also read as D_800971AC and D_800971B0 */

/* ---- libultra functions (os.h prototypes; aliases in offroad_names.h) ---- */

#define osPiStartDma func_800613C0
#define osInvalDCache func_80061BD0
#define osCreateMesgQueue func_80061EF0
#define osRecvMesg func_800623F0
#define osVirtualToPhysical func_80062D10

/* Threads and messages. */
extern void osCreateThread(OSThread *thread, OSId id, void (*entry)(void *), void *arg, void *stack, OSPri priority);
extern void osStartThread(OSThread *thread);
extern OSPri osGetThreadPri(OSThread *thread);
extern void osSetThreadPri(OSThread *thread, OSPri priority);
extern void osCreateMesgQueue(OSMesgQueue *mq, OSMesg *msg, s32 count);
extern s32 osSendMesg(OSMesgQueue *mq, OSMesg msg, s32 flags);
extern s32 osJamMesg(OSMesgQueue *mq, OSMesg msg, s32 flags);
extern s32 osRecvMesg(OSMesgQueue *mq, OSMesg *msg, s32 flags);
extern void osSetEventMesg(OSEvent event, OSMesgQueue *mq, OSMesg msg);
extern s32 osSetTimer(OSTimer *timer, OSTime value, OSTime interval, OSMesgQueue *mq, OSMesg msg);
extern OSThread *__osPopThread(OSThread **queue);

/* Interrupts, caches, addresses. */
extern OSIntMask osGetIntMask(void); /* current CPU and RCP interrupt mask */
extern OSIntMask osSetIntMask(OSIntMask mask);
extern void osInvalDCache(void *addr, s32 size);
extern void osInvalICache(void *addr, s32 size);
extern void osWritebackDCache(void *addr, s32 size);
extern u32 osVirtualToPhysical(void *addr);
extern u32 __osSetFpcCsr(u32 value);
extern u32 __osSpGetStatus(void); /* SP status register */
extern void __osSpSetStatus(u32 value);
/* __assert(expression, file, line): an empty stub in this ROM. Not aliased:
 * __assert is already a linker symbol. */
extern void func_80062DC0(char *expression, char *file, s32 line);

/* PI. */
extern void osCreatePiManager(OSPri priority, OSMesgQueue *cmdQ, OSMesg *cmdBuf, s32 cmdMsgCnt);
extern s32 osPiStartDma(OSIoMesg *mb, s32 priority, s32 direction, u32 devAddr, void *dramAddr, u32 size, OSMesgQueue *mq);

/* VI. */
extern void osViSetEvent(OSMesgQueue *mq, OSMesg msg, u32 retraceCount);
extern void osViSetMode(OSViMode *mode);
extern void osViBlack(u8 active);
extern __OSViContext *__osViGetCurrentContext(void);

/* SI, controllers, Controller Pak and Rumble Pak. */
extern s32 __osSiRawStartDma(s32 direction, void *dramAddr);
extern s32 osContInit(OSMesgQueue *mq, u8 *bitpattern, OSContStatus *status);
extern s32 osContStartQuery(OSMesgQueue *mq);
extern void osContGetQuery(OSContStatus *status);
extern s32 osContStartReadData(OSMesgQueue *mq);
extern void osContGetReadData(OSContPad *pad);
extern s32 osContSetCh(u8 channels);
extern void __osContGetInitData(u8 *pattern, OSContStatus *data);
extern void __osPackRequestData(u8 command);
extern s32 osPfsInit(OSMesgQueue *mq, OSPfs *pfs, s32 channel);
extern s32 osPfsRepairId(OSPfs *pfs);
extern s32 osPfsAllocateFile(OSPfs *pfs, u16 companyCode, u32 gameCode, u8 *gameName, u8 *extName, s32 length, s32 *fileNo);
extern s32 osPfsFindFile(OSPfs *pfs, u16 companyCode, u32 gameCode, u8 *gameName, u8 *extName, s32 *fileNo);
extern s32 osPfsDeleteFile(OSPfs *pfs, u16 companyCode, u32 gameCode, u8 *gameName, u8 *extName);
extern s32 osPfsReadWriteFile(OSPfs *pfs, s32 fileNo, u8 flag, s32 offset, s32 size, u8 *data);
extern s32 osPfsFileState(OSPfs *pfs, s32 fileNo, OSPfsState *state);
extern s32 osPfsFreeBlocks(OSPfs *pfs, s32 *bytesNotUsed);
extern s32 __osPfsReleasePages(OSPfs *pfs, __OSInode *inode, u8 startPage, u16 *sum, u8 bank, __OSInodeUnit *lastPage, s32 flag);
extern s32 __osBlockSum(OSPfs *pfs, u8 pageNo, u16 *sum, u8 bank);
extern s32 osMotorInit(OSMesgQueue *mq, OSPfs *pfs, s32 channel);
extern s32 osMotorStart(OSPfs *pfs);
extern s32 osMotorStop(OSPfs *pfs);

/* libultra globals without SDK-name aliases (the SDK names are linker
 * symbols already). */
extern __OSViContext *D_80085E14; /* __osViNext */
extern OSPifRam D_80094B00; /* __osContPifRam */
extern OSPifRam __osPfsPifRam;
extern OSPifRam D_80096188[4]; /* osMotorStart packets, one per channel */
extern OSPifRam D_8012C020[4]; /* osMotorStop packets, one per channel */
extern OSMesgQueue D_800D53F8; /* __osPiAccessQueue */
extern OSMesgQueue __osSiAccessQueue;

/* Game threads, queues and messages handed to libultra (boot, DMA and video
 * scheduler code, 0x8004EF70-0x8004FE60). */
extern OSThread gIdleThread, gMainThread, gDmaThreadObj, gVideoThread, gPalTimerThread;
extern OSMesgQueue gPiCmdQueue, gDmaMesgQueue, gVideoQueue, gPalTimerQueue;
extern OSMesg gPiCmdBuf[480], gDmaMesgs[1], gVideoMesgs[32], gPalTimerMesgs[2];
extern OSMesg gDmaRecvMesg; /* DmaThread's receive slot; never read */
extern OSIoMesg gDmaIoMesg;
extern OSTimer gPalTimer; /* PAL: ticks PalTimerThread once per frame */

/* libultra globals the game reads (osTvType at its fixed address, VI mode tables). */
extern s32 osTvType; /* fixed at 0x80000300: 0 PAL, 1 NTSC, 2 MPAL */
extern OSViMode osViModeNtscLpn1, osViModePalLpn1, osViModeMpalLpn1; /* libultra VI mode tables */

#endif
