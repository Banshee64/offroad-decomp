#!/usr/bin/env python3
"""Exercise matched boot, audio initialization, and completion C with SDK stubs."""
from pathlib import Path
import subprocess
import tempfile
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules

ROOT = Path(__file__).resolve().parents[1]
SEPARATE = [
    '#define OFFROAD_HOST_TEST\n#include "src/c_targets/func_8004EFCC.c"\n',
]
HARNESS = r'''
#include <assert.h>
#include <setjmp.h>
#include <stdint.h>
#include <stdio.h>
#define OFFROAD_HOST_TEST
#include "src/c_targets/func_8004FFA4.c"
#include "src/c_targets/func_80050128.c"
#include "src/c_targets/func_8004F7A4.c"
#include "src/c_targets/func_8004F7F0.c"
/* func_8004EFCC declares these globals with different qualifiers from the other
   sources; built as a separate translation unit (as in the game). */
void func_8004EFCC(void *argument);

/* Qualifiers follow the declarations of src/game/boot.c. */
s32 D_80000300;
volatile s32 D_800849F0; /* gSoundReady */
s32 D_800963D8,D_80100138;
volatile s32 D_800963A8;
u32 D_8006D0C4;
void *D_80096988;
void *volatile D_800849FC;
s16 D_800904B8;
volatile u16 D_80094A64;
GfxListSlot D_80105EB0[4]; /* checked word by word */
void (*D_80088390)(void);
OSViMode D_80084D40,D_800851A0,D_80085600;
OSMesgQueue D_8008A000; /* gPiCmdQueue */
OSThread D_800886C8; /* gMainThread */
/* func_8004EFCC passes the idle stack top as D_80088880 + 0x1000, which is
   D_80089880 (the PI manager buffer) in the game's layout. */
u8 boot_stack_layout[0x1000 + 480 * 4] __attribute__((aligned(8)));
extern OSMesg D_80089880[480];
__asm__(".globl D_80088880\n.set D_80088880, boot_stack_layout\n"
        ".globl D_80089880\n.set D_80089880, boot_stack_layout + 0x1000");
ALHeap D_8012C508; /* gAudioHeap */
u8 D_800971F0[64],D_00C75030[4],D_00C84340[4],D_00C871C0[4];
OSMesgQueue D_800CF5F0; /* gPalTimerQueue */
OffroadOSTask D_80084A08;
static int events[64],count,cases,region,boot,allocation,allocation_null;
static SeqPlayer audio_context;
static int buffer[3],pending,replacement;
static int yielded,mutate,receives,callbacks,callback_mode;
static u32 size1,size2,size3;
static void *mode_expected,*launched;
static jmp_buf stop;
static void event(int n) { assert(count<64); events[count++]=n; }
void func_8005DB70(s32 p) { assert(p==254); event(1); }
void func_8005DF00(OSViMode *p) { assert(p==mode_expected); event(2); }
void func_8005E400(u8 p) {
    assert(p==1 && !D_800963D8 && D_80096988==mode_expected); event(3);
}
void func_8005DF50(u32 f) { assert(f==D_8006D0C4 && D_80100138==1); event(4); }
void func_800609F0(OSPri priority,OSMesgQueue *q,OSMesg *storage,s32 capacity) {
    assert(priority==150 && q==&D_8008A000 && storage==D_80089880 && capacity==480); event(5);
}
void func_8004F0CC(void *arg) { (void)arg; assert(0); }
void func_80061F20(OSThread *thread,OSId id,void (*entry)(void *),void *arg,void *stack,OSPri priority) {
    assert(thread==&D_800886C8 && id==2 && entry==func_8004F0CC && !arg);
    assert(stack==D_80089880 && priority==10); event(6);
}
void func_800628B0(OSThread *thread) {
    assert(boot && thread==&D_800886C8); event(7); longjmp(stop,1);
}
void func_8005C380(void *heap,void *base,u32 bytes) {
    assert(heap==&D_8012C508 && base==D_800971F0 && bytes==0x38400); event(10);
}
void func_8004FF9C(void) { event(11); }
void func_80057140(void (*hook)(void)) { assert(hook==func_8004FF9C); hook(); }
void func_800502BC(AudioConfig *config) {
    assert(config->framesPerSecond==(region==0?50.0f:60.0f));
    assert(config->outputRate==22050 && config->maxCmds==0x1000);
    assert(config->heap==&D_8012C508 && config->waveRom==(s32)(uintptr_t)D_00C871C0);
    assert(!config->fxType && !config->fxParams); event(12);
}
void func_80053040(s8 n) { assert(!n); event(13); }
void func_8005328C(s8 n) { assert(!n); event(14); }
u32 func_80051620(u32 rom) { assert(rom==(u32)(uintptr_t)D_00C75030); event(15); return size1; }
void *func_8005C3C0(u8 *a,s32 b,ALHeap *heap,s32 n,s32 size) {
    u32 expected=allocation==0?size1:allocation==1?size2:size3;
    assert(!a && !b && heap==&D_8012C508 && n==1 && (u32)size==expected);
    assert(allocation<3); event(16+allocation); allocation++;
    return allocation_null?0:&buffer[allocation-1];
}
void func_800518EC(u32 rom,void *data,u32 size) {
    assert(rom==(u32)(uintptr_t)D_00C75030 && size==size1);
    assert(data==(allocation_null?0:&buffer[0])); event(19);
}
SeqPlayer *func_80051324(void) { event(20); return &audio_context; }
u32 func_8005BAD0(SeqPlayer *ctx,u32 rom) {
    assert(ctx==&audio_context && rom==(u32)(uintptr_t)D_00C84340); event(21); return size2;
}
void func_8005BB94(SeqPlayer *ctx,u32 rom,s32 mode,void *data,u32 size) {
    assert(ctx==&audio_context && rom==(u32)(uintptr_t)D_00C84340 && !mode && size==size2);
    assert(data==(allocation_null?0:&buffer[1])); event(22);
}
void func_80052B18(void) { event(23); }
s32 func_8005B5BC(void) { event(24); return 165; }
u32 func_8005C0E0(s32 n,s32 total) { assert(!n && total==165); event(25); return size3; }
void func_8005C15C(s32 n,s32 total,void *memory) {
    assert(!n && total==165 && memory==(allocation_null?0:&buffer[2])); event(26);
}
static void callback(void) { callbacks++; if(callback_mode==2) D_80088390=0; }
s32 func_800623F0(OSMesgQueue *q,OSMesg *message,s32 block) {
    assert(q==&D_800CF5F0 && !message && block==1);
    if(receives==8) longjmp(stop,1);
    if(callback_mode==3) D_80088390=(receives&1)?callback:0;
    receives++; return 0;
}
s32 func_8005DAE0(void *task) {
    assert(task==&D_80084A08); event(30);
    if(mutate) D_800849FC=&replacement;
    return yielded;
}
void func_8004FE8C(void *task) { launched=task; event(31); }
void func_8004FE60(void) { event(32); }
static void run_boot(int r,u32 f) {
    count=0; boot=1; D_80000300=r; D_8006D0C4=f;
    D_800963D8=99; D_80100138=0; D_80096988=0;
    mode_expected=r==1?(void *)&D_80084D40:r==2?(void *)&D_80085600:(void *)&D_800851A0;
    if(!setjmp(stop)) func_8004EFCC(0);
    assert(count==7);
    for(int i=0;i<count;i++) assert(events[i]==i+1);
    boot=0; cases++;
}
static void run_audio(int r,u32 a,u32 b,u32 c,int nulls) {
    const int expected[]={10,11,12,13,14,15,16,19,20,21,17,20,22,23,24,25,18,24,26};
    count=allocation=0; region=r; D_80000300=r; D_800849F0=0;
    allocation_null=nulls; size1=a; size2=b; size3=c;
    func_8004FFA4();
    assert(count==(int)(sizeof(expected)/sizeof(*expected)) && allocation==3 && D_800849F0==1);
    for(int i=0;i<count;i++) assert(events[i]==expected[i]);
    cases++;
}
static void run_completion(int active,int kind,int slot,int y,int m) {
    count=0; launched=0; yielded=y; mutate=m;
    D_800849FC=active?&pending:0; D_800904B8=kind; D_800963A8=slot; D_80094A64=7;
    for(int i=0;i<4;i++) for(int j=0;j<5;j++) ((u32 *)&D_80105EB0[i])[j]=0x12345678;
    func_8004F7F0();
    if(active && kind) {
        assert(count==1 && events[0]==32 && !D_800849FC);
        assert(D_800963A8==slot && D_80094A64==7 && D_800904B8==kind);
    } else if(active) {
        assert(count==2 && events[0]==30 && events[1]==31);
        assert(launched==(m?&replacement:&pending) && D_800904B8==1);
        assert(D_800963A8==(y?slot:-1) && D_80094A64==(y?7:0));
    } else {
        assert(count==1 && events[0]==32 && D_800963A8==-1 && D_80094A64==7);
    }
    for(int i=0;i<4;i++) for(int j=0;j<5;j++) {
        u32 want=(!active || (!kind && !y)) && i==slot && j==3?1:0x12345678;
        assert(((u32 *)&D_80105EB0[i])[j]==want);
    }
    cases++;
}
static void run_callback(int mode) {
    callback_mode=mode; receives=callbacks=0; D_80088390=mode?callback:0;
    if(!setjmp(stop)) func_8004F7A4(0);
    assert(receives==8 && callbacks==(mode==0?0:mode==1?8:mode==2?1:4)); cases++;
}
int main(void) {
    const u32 sizes[]={0,1,15,16,65535,0x80000000U,0xffffffffU};
    const int kinds[]={0,1,-1,32767,-32768};
    for(int r=-1;r<=3;r++) for(int f=0;f<64;f++) run_boot(r,(u32)f);
    for(int r=-1;r<=3;r++) for(int a=0;a<7;a++) for(int b=0;b<7;b++)
    for(int c=0;c<7;c++) for(int n=0;n<2;n++) run_audio(r,sizes[a],sizes[b],sizes[c],n);
    for(int a=0;a<2;a++) for(int k=0;k<5;k++) for(int s=0;s<4;s++)
    for(int y=0;y<2;y++) for(int m=0;m<2;m++) run_completion(a,kinds[k],s,y,m);
    for(int m=0;m<4;m++) run_callback(m);
    printf("Boot/audio/completion: %d synthetic cases passed\n",cases);
}
'''


def main():
    with tempfile.TemporaryDirectory(prefix="boot-audio-") as tmp:
        source, binary = Path(tmp) / "test.c", Path(tmp) / "test"
        source.write_text(resolve_includes(HARNESS))
        separate = [source.with_name("separate%d.c" % i) for i in range(len(SEPARATE))]
        for unit, text in zip(separate, SEPARATE):
            unit.write_text(resolve_includes(text))
        subprocess.run(["cc", "-std=gnu99", "-O2", "-Wall", "-Wextra", "-Werror", "-Wno-unused-parameter", "-Wno-unused-variable",
                        "-no-pie", "-fno-strict-aliasing", "-fsanitize=undefined",
                        "-fno-sanitize-recover=all", "-I", str(ROOT), "-I", str(ROOT / "include"),
                        str(source), *map(str, separate), "-o", str(binary)], check=True)
        subprocess.run([str(binary)], check=True)


if __name__ == "__main__":
    main()
