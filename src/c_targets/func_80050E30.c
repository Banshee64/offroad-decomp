/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;
typedef short s16;
typedef int s32;
typedef float f32;
typedef struct ALLink {
    struct ALLink *next;
    struct ALLink *prev;
} ALLink;

typedef struct {
    ALLink node;
    s32 startAddr;
    u32 lastFrame;
    char *ptr;
} AMDMABuffer;

typedef struct {
    u8 initialized;
    AMDMABuffer *firstUsed;
    AMDMABuffer *firstFree;
} AMDMAState;

typedef void *OSMesg;

extern u32 D_80084A50;
extern u32 D_80084A54;
extern u32 D_80084AF8;
extern char D_80087BCC[];
extern AMDMAState D_8008B570;
extern s32 D_8008B598[];
extern s32 func_800623F0(void *, OSMesg *, s32);
extern void func_8005714C(char *, s32, s32);
extern void func_8005C32C(ALLink *, ALLink *);
extern void func_8005C34C(ALLink *);

/* __clearAudioDMA: retire DMA buffers unused for more than the frame lag. */
void func_80050E30(void)
{
    u32 i;
    OSMesg iomsg;
    AMDMABuffer *dmaPtr, *nextPtr;

    for (i = 0; i < D_80084A54; i++) {
        if (func_800623F0(D_8008B598, &iomsg, 0) == -1) {
            func_8005714C(D_80087BCC, 0, 0);
        }
    }
    dmaPtr = D_8008B570.firstUsed;
    while (dmaPtr) {
        nextPtr = (AMDMABuffer *)dmaPtr->node.next;
        if (dmaPtr->lastFrame + D_80084AF8 < D_80084A50) {
            if (D_8008B570.firstUsed == dmaPtr) {
                D_8008B570.firstUsed = (AMDMABuffer *)dmaPtr->node.next;
            }
            func_8005C34C((ALLink *)dmaPtr);
            if (D_8008B570.firstFree) {
                func_8005C32C((ALLink *)dmaPtr, (ALLink *)D_8008B570.firstFree);
            } else {
                D_8008B570.firstFree = dmaPtr;
                dmaPtr->node.next = 0;
                dmaPtr->node.prev = 0;
            }
        }
        dmaPtr = nextPtr;
    }
    D_80084A54 = 0;
    D_80084A50++;
}
