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
typedef long long Acmd;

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
    s16 *data;
    u8 unk4[0x44];
} AudioInfo;

typedef struct {
    u8 unk0[0x14];
    void *heap;
    s32 outputRate;
} ALSynConfig;

typedef struct {
    f32 framesPerField;
    s32 unk4;
    s32 maxACMDSize;
} AMConfig;

typedef struct {
    Acmd *ACMDList[2];
    AudioInfo *audioInfo[3];
    u8 g[0x4C];
} AMAudioMgr;

extern s32 D_80084AE8;
extern s32 D_80084AEC;
extern s32 D_80084AF0;
extern s32 D_80084AF4;
extern s32 D_80084AFC;
extern AMAudioMgr D_8008B510;
extern AMDMABuffer *D_8008B57C;
extern u32 D_8008B580;
extern u32 D_8008B584;
extern u32 D_8008B588;
extern s32 D_8008B58C;
extern void *D_8008B590;
extern void *D_8008B594;
extern void *D_8008B598;
extern void *D_8008B5B0;
extern void **D_8008B5B4;
extern void func_800501A0(void *, u8, s32);
extern void func_8005C2D0(void *, ALSynConfig *);
extern void func_8005C32C(ALLink *, ALLink *);
extern void *func_8005C3C0(char *, s32, void *, s32, s32);
extern void func_80061EF0(void *, void **, s32);

/* Audio manager setup: frame sizes, voice, DMA, command and output buffers. */
void func_800504B0(ALSynConfig *c, AMConfig *amc)
{
    u32 i;
    f32 fsize;

    fsize = (f32)c->outputRate / amc->framesPerField;
    D_8008B584 = fsize;
    if (D_8008B584 < fsize) {
        D_8008B584++;
    }
    if (D_8008B584 & 0xF) {
        D_8008B584 = (D_8008B584 & ~0xF) + 0x10;
    }
    D_8008B580 = D_8008B584 - 16;
    D_8008B588 = D_8008B584 + 16 + D_80084AF4;

    D_8008B590 = func_8005C3C0(0, 0, c->heap, 1, D_80084AFC * 0x1C);
    func_800501A0(D_8008B590, 0, D_80084AFC * 0x1C);
    D_8008B594 = func_8005C3C0(0, 0, c->heap, 1, D_80084AFC);
    func_800501A0(D_8008B594, 0, D_80084AFC);

    D_8008B57C = func_8005C3C0(0, 0, c->heap, 1, D_80084AE8 * sizeof(AMDMABuffer));
    func_800501A0(D_8008B57C, 0, D_80084AE8 * sizeof(AMDMABuffer));
    D_8008B57C[0].node.prev = 0;
    D_8008B57C[0].node.next = 0;
    for (i = 0; i < D_80084AE8 - 1; i++) {
        func_8005C32C((ALLink *)&D_8008B57C[i + 1], (ALLink *)&D_8008B57C[i]);
        D_8008B57C[i].ptr = func_8005C3C0(0, 0, c->heap, 1, D_80084AF0);
        func_800501A0(D_8008B57C[i].ptr, 0, D_80084AF0);
    }
    D_8008B57C[i].ptr = func_8005C3C0(0, 0, c->heap, 1, D_80084AF0);
    func_800501A0(D_8008B57C[i].ptr, 0, D_80084AF0);

    for (i = 0; i < 2; i++) {
        D_8008B510.ACMDList[i] = func_8005C3C0(0, 0, c->heap, 1, amc->maxACMDSize * sizeof(Acmd));
        func_800501A0(D_8008B510.ACMDList[i], 0, amc->maxACMDSize * sizeof(Acmd));
    }
    D_8008B58C = amc->maxACMDSize;
    for (i = 0; i < 3; i++) {
        D_8008B510.audioInfo[i] = func_8005C3C0(0, 0, c->heap, 1, sizeof(AudioInfo));
        func_800501A0(D_8008B510.audioInfo[i], 0, sizeof(AudioInfo));
        D_8008B510.audioInfo[i]->data = func_8005C3C0(0, 0, c->heap, 1, D_8008B588 * 4);
        func_800501A0(D_8008B510.audioInfo[i]->data, 0, D_8008B588 * 4);
    }

    D_8008B5B0 = func_8005C3C0(0, 0, c->heap, 1, D_80084AEC * 0x18);
    func_800501A0(D_8008B5B0, 0, D_80084AEC * 0x18);
    D_8008B5B4 = func_8005C3C0(0, 0, c->heap, 1, D_80084AEC * 4);
    func_800501A0(D_8008B5B4, 0, D_80084AEC * 4);
    func_80061EF0(&D_8008B598, D_8008B5B4, D_80084AEC);
    func_8005C2D0(D_8008B510.g, c);
}
