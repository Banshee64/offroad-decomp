#include "offroad_dma_matching.h"

/* Only the first seven configuration words are initialized at this call site. */
typedef struct {
    float refreshRate;
    u32 sampleRate, commandCapacity;
    void *heap;
    u32 bankRom, flags, reserved18;
    u8 remaining[0x44];
} OffroadAudioBootConfig;
extern u8 D_8012C508[], D_800971F0[];
extern u8 D_00C75030[], D_00C84340[], D_00C871C0[];
extern volatile s32 D_80000300;
extern void func_8005C380(void *, void *, u32), func_80057140(void (*)(void));
extern void func_8004FF9C(void), func_800502BC(OffroadAudioBootConfig *);
extern void func_80053040(s32), func_8005328C(s32);
extern u32 func_80051620(u32);
extern void *func_8005C3C0(void *, s32, void *, s32, u32);
extern void func_800518EC(u32, void *, u32);
extern void *func_80051324(void);
extern u32 func_8005BAD0(void *, u32);
extern void func_8005BB94(void *, u32, s32, void *, u32);
extern void func_80052B18(void), func_80050128(void);

void func_8004FFA4(void)
{
    OffroadAudioBootConfig config;
    u32 size;
    u32 bankSize;
    void *data;
    func_8005C380(D_8012C508, D_800971F0, 0x38400);
    {
        typedef void (*Callback)(void);
        DMA_LOCAL(Callback, callback, "$4");
        callback = func_8004FF9C;
        DMA_KEEP(callback);
        DMA_NOP();
        func_80057140(callback);
    }
    if (D_80000300 == 0) config.refreshRate = 50.0f;
    else config.refreshRate = 60.0f;
    config.sampleRate = 22050;
    config.commandCapacity = 0x1000;
    config.heap = D_8012C508;
    config.bankRom = (u32)(unsigned long)D_00C871C0;
    config.flags = 0;
    config.reserved18 = 0;
    func_800502BC(&config);
    func_80053040(0);
    func_8005328C(0);
    size = func_80051620((u32)(unsigned long)D_00C75030);
    data = func_8005C3C0(0, 0, D_8012C508, 1, size);
    func_800518EC((u32)(unsigned long)D_00C75030, data, size);
    bankSize = func_8005BAD0(func_80051324(), (u32)(unsigned long)D_00C84340);
    data = func_8005C3C0(0, 0, D_8012C508, 1, bankSize);
    func_8005BB94(func_80051324(), (u32)(unsigned long)D_00C84340, 0, data, bankSize);
    func_80052B18();
    func_80050128();
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
