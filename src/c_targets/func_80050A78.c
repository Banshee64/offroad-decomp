/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;
typedef short s16;
typedef int s32;
typedef unsigned long long u64;
typedef float f32;
typedef struct ALLink {
    struct ALLink *next;
    struct ALLink *prev;
} ALLink;

typedef struct {
    ALLink node;
    u32 startAddr;
    u32 lastFrame;
    char *ptr;
} AMDMABuffer;

typedef struct {
    u8 initialized;
    AMDMABuffer *firstUsed;
    AMDMABuffer *firstFree;
} AMDMAState;

typedef struct {
    u32 type;
    u32 flags;
    u64 *ucode_boot;
    u32 ucode_boot_size;
    u64 *ucode;
    u32 ucode_size;
    u64 *ucode_data;
    u32 ucode_data_size;
    u64 *dram_stack;
    u32 dram_stack_size;
    u64 *output_buff;
    u64 *output_buff_size;
    u64 *data_ptr;
    u32 data_size;
    u64 *yield_data_ptr;
    u32 yield_data_size;
} OSTask_t;

typedef struct {
    s16 *data;
    s16 frameSamples;
    OSTask_t task;
} AudioInfo;

typedef long long Acmd;
typedef s32 (*ALDMAproc)(s32, s32, void *);

extern u32 D_80084A50;
extern u32 D_80084A54;
extern u32 D_80084A58;
extern AudioInfo *D_80084A60;
extern s32 D_80084AF0;
extern s32 D_80084AF4;
extern u64 rspbootTextStart[];
extern u64 rspbootTextEnd[];
extern u64 aspMainTextStart[];
extern u64 aspMainDataStart[];
extern char D_80087BB4[];
extern char D_80087BC0[];
extern Acmd *D_8008B510[];
extern AMDMAState D_8008B570;
extern AMDMABuffer *D_8008B57C;
extern u32 D_8008B580;
extern s32 D_8008B584;
extern u32 D_8008B58C;
extern s32 D_8008B598[];
typedef struct {
    u8 unk0[0x18];
} OSIoMesg;

extern OSIoMesg *D_8008B5B0;
extern void func_80050E30(void);
extern void func_8005714C(char *, s32, s32);
extern void func_8005C32C(ALLink *, ALLink *);
extern void func_8005C34C(ALLink *);
extern Acmd *func_8005C6DC(Acmd *, s32 *, s16 *, s32);
extern u32 func_8005D6A0(void);
extern void func_8005D7E0(void *, u32);
extern s32 func_800613C0(void *, s32, s32, u32, void *, u32, void *);
extern s32 func_80062D10(void *);

/* __amHandleFrameMsg: build this frame's audio task; returns the task. */
OSTask_t *func_80050A78(AudioInfo *info)
{
    s32 pad;
    s16 *audioPtr;
    Acmd *cmdp;
    s32 cmdLen;
    OSTask_t *t;

    func_80050E30();
    audioPtr = (s16 *)func_80062D10(info->data);
    if (D_80084A60) {
        func_8005D7E0(D_80084A60->data, D_80084A60->frameSamples << 2);
    }
    info->frameSamples = 16 + ((D_8008B584 - (func_8005D6A0() >> 2) + D_80084AF4) & ~0xF);
    if (info->frameSamples < D_8008B580) {
        info->frameSamples = D_8008B580;
    }
    cmdp = func_8005C6DC(D_8008B510[D_80084A58], &cmdLen, audioPtr, info->frameSamples);
    if (D_8008B58C < cmdLen) {
        func_8005714C(D_80087BB4, 0, 0);
    }
    t = &info->task;
    t->type = 2;
    t->flags = 0;
    t->ucode_boot = rspbootTextStart;
    t->ucode_boot_size = (s32)rspbootTextEnd - (s32)rspbootTextStart;
    t->ucode = aspMainTextStart;
    t->ucode_data = aspMainDataStart;
    t->ucode_data_size = 0x800;
    t->data_ptr = (u64 *)D_8008B510[D_80084A58];
    t->data_size = (cmdp - D_8008B510[D_80084A58]) * sizeof(Acmd);
    t->dram_stack = 0;
    t->dram_stack_size = 0;
    t->output_buff = 0;
    t->output_buff_size = 0;
    t->yield_data_ptr = 0;
    t->yield_data_size = 0;
    return t;
}

/* __amDMA: return a physical address holding [addr, addr + len). */
s32 func_80050C28(s32 addr, s32 len, void *state)
{
    void *foundBuffer;
    s32 delta;
    s32 addrEnd, buffEnd;
    AMDMABuffer *dmaPtr, *lastDmaPtr;

    lastDmaPtr = 0;
    dmaPtr = D_8008B570.firstUsed;
    addrEnd = addr + len;
    while (dmaPtr) {
        buffEnd = dmaPtr->startAddr + D_80084AF0;
        if (dmaPtr->startAddr > addr) {
            break;
        } else if (addrEnd <= buffEnd) {
            dmaPtr->lastFrame = D_80084A50;
            foundBuffer = dmaPtr->ptr + addr - dmaPtr->startAddr;
            return func_80062D10(foundBuffer);
        }
        lastDmaPtr = dmaPtr;
        dmaPtr = (AMDMABuffer *)dmaPtr->node.next;
    }
    dmaPtr = D_8008B570.firstFree;
    if (!dmaPtr) {
        func_8005714C(D_80087BC0, 0, 0);
        return func_80062D10(D_8008B570.firstUsed);
    }
    D_8008B570.firstFree = (AMDMABuffer *)dmaPtr->node.next;
    func_8005C34C((ALLink *)dmaPtr);
    if (lastDmaPtr) {
        func_8005C32C((ALLink *)dmaPtr, (ALLink *)lastDmaPtr);
    } else if (D_8008B570.firstUsed) {
        lastDmaPtr = D_8008B570.firstUsed;
        D_8008B570.firstUsed = dmaPtr;
        dmaPtr->node.next = (ALLink *)lastDmaPtr;
        dmaPtr->node.prev = 0;
        lastDmaPtr->node.prev = (ALLink *)dmaPtr;
    } else {
        D_8008B570.firstUsed = dmaPtr;
        dmaPtr->node.next = 0;
        dmaPtr->node.prev = 0;
    }
    foundBuffer = dmaPtr->ptr;
    delta = addr & 1;
    addr -= delta;
    dmaPtr->startAddr = addr;
    dmaPtr->lastFrame = D_80084A50;
    func_800613C0(&D_8008B5B0[D_80084A54++], 1, 0, addr, foundBuffer, D_80084AF0, D_8008B598);
    return func_80062D10(foundBuffer) + delta;
}

/* __amDmaNew */
ALDMAproc func_80050DFC(void)
{
    if (!D_8008B570.initialized) {
        D_8008B570.firstUsed = 0;
        D_8008B570.firstFree = D_8008B57C;
        D_8008B570.initialized = 1;
    }
    return (ALDMAproc)func_80050C28;
}
