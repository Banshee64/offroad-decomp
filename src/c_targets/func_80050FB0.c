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
typedef struct ALPlayer {
    struct ALPlayer *next;
    void *clientData;
    s32 (*handler)(void *);
    s32 callTime;
    s32 samplesLeft;
} ALPlayer;

extern s32 D_80084D00;
extern ALPlayer D_8008B5F0;
extern void *D_8008B604;
extern s32 func_80057308(void);
extern void func_8005CAB0(s32, ALPlayer *);

s32 func_80051004(void *node);

/* Register the sequencer tick as a synthesizer player. */
void func_80050FB0(void)
{
    D_8008B5F0.next = 0;
    D_8008B5F0.handler = func_80051004;
    D_8008B5F0.clientData = D_8008B604;
    D_8008B5F0.callTime = 0;
    D_8008B5F0.samplesLeft = 0;
    func_8005CAB0(D_80084D00, &D_8008B5F0);
}

/* Player callback: advance the sequencer and ask again in 8333 us. */
s32 func_80051004(void *node)
{
    func_80057308();
    return 8333;
}
