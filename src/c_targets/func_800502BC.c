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
typedef struct {
    s32 maxVVoices;
    s32 maxPVoices;
    s32 maxUpdates;
    s32 maxFXbusses;
    void *dmaproc;
    void *heap;
    s32 outputRate;
    u8 fxType;
    s32 *params;
} ALSynConfig;

typedef struct {
    f32 framesPerField;
    u32 outputRate;
    s32 maxACMDSize;
    void *heap;
    s32 unk10;
    s32 fxType;
    s32 *params;
} AudioConfig;

extern s32 D_80084A5C;
extern s32 D_80084A60;
extern s32 D_80084A64;
extern s32 D_80084AFC;
extern s32 D_80084B00;
extern s32 D_8008B5B8[];
extern void *D_8008B5D0[];
extern void *func_80050DFC(void);
extern s32 func_80050270(s32, f32);
extern void func_800504B0(ALSynConfig *, AudioConfig *);
extern void func_80050FB0(void);
extern void func_80051454(void);
extern void func_80059600(u32);
extern void func_80059638(s32);
extern s32 func_8005D6B0(u32);
extern void func_80061EF0(void *, void **, s32);

/* Start the audio driver from a game audio configuration. */
void func_800502BC(AudioConfig *cfg)
{
    ALSynConfig c;
    s32 pad[9];
    s32 i;
    s32 j;

    func_80061EF0(D_8008B5B8, D_8008B5D0, 8);
    D_80084A5C = 0;
    D_80084A60 = 0;
    func_80059638(cfg->unk10);
    c.maxVVoices = D_80084AFC;
    c.maxPVoices = D_80084AFC;
    c.maxUpdates = D_80084B00;
    c.dmaproc = func_80050DFC;
    c.fxType = cfg->fxType;
    func_80059600(cfg->outputRate);
    c.outputRate = func_8005D6B0(cfg->outputRate);
    c.heap = cfg->heap;
    if (c.fxType == 6) {
        cfg->params[1] = func_80050270(cfg->params[1], cfg->outputRate);
        for (i = 0, j = 2; i < cfg->params[0]; i++) {
            cfg->params[j] = func_80050270(cfg->params[j], cfg->outputRate);
            j++;
            cfg->params[j] = func_80050270(cfg->params[j], cfg->outputRate);
            j += 7;
        }
        c.params = cfg->params;
    }
    func_800504B0(&c, cfg);
    func_80050FB0();
    func_80051454();
    D_80084A64 = 1;
}
