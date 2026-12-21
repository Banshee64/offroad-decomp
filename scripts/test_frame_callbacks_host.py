#!/usr/bin/env python3
"""Check retail frame-callback sequencing with callees stubbed at their boundaries."""
from pathlib import Path
import subprocess
import tempfile
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules

ROOT = Path(__file__).resolve().parents[1]
SEPARATE = r'''
#define OFFROAD_HOST_TEST
#include "src/c_targets/func_80041444.c"
'''
HARNESS = r'''
#include <assert.h>
#include <stdint.h>
#include <setjmp.h>
#include <stdio.h>
#include <string.h>
#define OFFROAD_HOST_TEST
#include "src/c_targets/func_80041148.c"
#include "src/c_targets/func_80041248.c"
/* func_80041444 declares these globals without volatile; it is built as its own
   translation unit (as in the game) so the qualifiers do not clash. */
void func_80041444(void);
#include "src/c_targets/func_800416F8.c"
#include "src/c_targets/func_80041918.c"
#include "src/c_targets/func_80041118.c"

volatile s32 D_801001CC;
s32 D_8006EC20; /* plain in main_loop.c */
s32 D_800969AC;
s32 D_8006D0A0;
volatile s32 D_8012C1F0,D_8015E5B0;
s32 D_8009639C; /* plain in main_loop.c */
u32 D_8009599C;
s32 D_80102210;
u32 D_8012C500; /* plain in main_loop.c */
Camera D_80094A70[2]; /* gCameras */
Camera *D_80100100;
u32 D_800CF60C[2];
TrackSection sections[4];
TrackSection *D_80103AFC=sections;
void (*D_8012C350)(void);
static int events[128],expected[128],count,want,cases,kind,gate,change,mutate;
static int tick_mutate;
static int dispatch_calls;
static jmp_buf dispatch_stop;
static void dispatch_second(void);
static void dispatch_first(void) {
    assert((dispatch_calls++ & 1)==0);
    D_8012C350=dispatch_second;
}
static void dispatch_second(void) {
    assert((dispatch_calls++ & 1)==1);
    if(dispatch_calls==16) longjmp(dispatch_stop,1);
    D_8012C350=dispatch_first;
}
static void event(int id,int arg) { assert(count<128);events[count++]=id*100+arg; }
static void expect(int id,int arg) { assert(want<128);expected[want++]=id*100+arg; }
static void alternate(void) {}
void func_80016A28(s32 n) {
    assert(D_800969AC==(kind==2?2:7));
    if(kind!=2) assert(D_801001CC==0);
    if(kind==2) assert(D_80100100==(D_8009599C?&D_80094A70[1]:D_80094A70));
    event(1,n);
}
void func_800111EC(void) { event(2,0); }
s32 func_8004197C(s32 n) { event(3,n);return gate; }
void func_800110B0(void) { event(4,0); }
void func_80043EFC(void) { event(5,0); }
s32 func_8004D700(void) { event(6,0);if(change) D_8012C350=alternate; return 0; }
s32 func_80045020(s32 n) {
    assert(n>=0 && n<2);
    if(kind==3) assert(D_80100100==&D_80094A70[n]);
    event(7,n);
    if(mutate) D_8006D0A0=1-n;
    return 21+n;
}
void func_80044C14(s32 n,s32 axis) { event(8,n);event(9,axis); }
void func_8001856C(s32 n) { event(10,n); }
void func_8004D160(void) { event(11,0); }
void func_8001775C(s32 n) { event(12,n); }
void func_800451D0(s32 n) { event(13,n); }
void func_80011BD0(void) { event(14,0); }
void func_80044F68(s32 n) { event(15,n); }
void func_80044EF0(void) { event(16,0); }
void func_800380E0(s32 n) { event(17,n); }
void func_80039160(s32 n) { event(18,n); }
void func_80030C50(void) { event(19,0); }
void func_80041D4C(s32 n) { event(20,n); }
s32 func_8004F6CC(s32 n) {
    event(21,n);
    /* Supply an already-satisfied interrupt counter; no source-side loop escape. */
    D_801001CC=9;
    return 0;
}
void func_8004F600(void) { event(22,0); }
void func_80048358(void) { assert(D_8009639C==1);event(23,0); }
void func_80007930(void) {
    event(24,0);
    if(tick_mutate) { D_801001CC=123;D_8015E5B0=7; }
}
static void draw(int axis,int f) {
    expect(10,axis);expect((f&4)?11:12,0);expect(13,axis);expect(14,0);
}
static void finish(void) { expect(22,0);expect(23,0); }
static void check(void) {
    assert(count==want);
    for(int i=0;i<count;i++) {
        if(events[i]!=expected[i]) fprintf(stderr,"case=%d kind=%d event=%d got=%d expected=%d\n",cases,kind,i,events[i],expected[i]);
        assert(events[i]==expected[i]);
    }
    cases++;
}
static void run(int k,int display,int g,int ch,int mu,int f,int state,int pause,int maximum,u32 frames) {
    kind=k;gate=g;change=ch;mutate=mu;count=want=0;
    D_801001CC=7;D_800969AC=-1;D_8006D0A0=display;
    D_8009599C=display;D_8006EC20=pause;D_80102210=state;
    D_8012C500=frames;D_8012C1F0=maximum;D_8015E5B0=2;D_8009639C=0;
    D_800CF60C[0]=3;D_800CF60C[1]=1;memset(sections,0,sizeof(sections));
    sections[3].flags=f&4;sections[1].flags=(f&8)?4:0;
    void (*callbacks[])(void)={func_80041148,func_80041248,func_80041444,func_800416F8};
    D_8012C350=callbacks[k];D_80100100=0;
    int overlay=!pause && (u32)(state-3)<2;
    if(k==2) {
        expect(5,0);
        for(int d=0;d<2;d++) {
            int axis=mu?1-d:d;
            expect(1,1);expect(7,d);expect(8,21+d);expect(9,axis);
            draw(axis,axis?sections[1].flags:sections[3].flags);
            if(overlay) expect(17,d);
            if(!d) { expect(21,0);expect(22,0); }
            else { expect(15,1-axis);expect(16,0);expect(19,0);expect(21,0);finish(); }
        }
    } else {
        expect(1,k==3);expect(2,0);
        if(k) expect(3,k==3);
        if(!k || !g) { expect(4,0);expect(5,0); }
        expect(6,0);
        if(!k || !ch) {
            if(k==1) {
                if(!display) { expect(15,0);expect(16,0); }
                else { expect(7,0);expect(8,21);expect(9,0); }
                draw(0,sections[3].flags);if(overlay) expect(17,0);
            } else if(k==3) {
                int axis=mu?1-display:display;
                expect(7,display);expect(8,21+display);expect(9,axis);
                draw(axis,axis?sections[1].flags:sections[3].flags);
                expect(15,1-axis);expect(16,0);if(overlay) expect(18,display);
            }
            expect(19,0);if(k) expect(20,k==3);expect(21,0);finish();
        }
    }
    callbacks[k]();check();
    int completed=k==0 || k==2 || !ch;
    assert(D_8012C500==frames+(u32)completed);
    assert(D_8009599C==(u32)(k==2?0:display^completed));
    assert(D_8009639C==completed);
    assert(D_801001CC==(completed?9:0));
    int updates=k==0 || (k==1 && !ch);
    assert(D_8012C1F0==(updates && 7>maximum?7:maximum));
    assert(D_8012C350==(k==2?func_800416F8:ch && k!=2?alternate:callbacks[k]));
}
int main(void) {
    for(int k=0;k<4;k++) for(int d=0;d<2;d++) for(int g=0;g<2;g++)
    for(int ch=0;ch<2;ch++) for(int mu=0;mu<2;mu++) for(int f=0;f<16;f+=4)
    for(int s=2;s<6;s++) for(int p=0;p<2;p++) for(int max=6;max<9;max++)
    for(int wrap=0;wrap<2;wrap++) run(k,d,g,ch,mu,f,s,p,max,wrap?UINT32_MAX:9);
    const u32 ticks[]={0,1,0x7fffffff,0xffffffff};
    const u32 limits[]={0,2,4,5,0x7fffffff,0xffffffff};
    for(int p=0;p<2;p++) for(int m=0;m<2;m++) for(int t=0;t<4;t++) for(int l=0;l<6;l++) {
        count=want=0;D_8006EC20=p;tick_mutate=m;
        D_801001CC=(s32)ticks[t];D_8015E5B0=(s32)limits[l];
        if(!p) expect(24,0);
        func_80041918();check();
        u32 limit=(!p&&m)?7:limits[l];
        assert((u32)D_801001CC==((!p&&m)?123:ticks[t])+1);
        assert((u32)D_8015E5B0==(limit>=5?2:limit));
    }
    dispatch_calls=0;D_8012C350=dispatch_first;
    if(!setjmp(dispatch_stop)) func_80041118();
    assert(dispatch_calls==16);cases++;
    printf("Frame callbacks: %d synthetic cases passed\n",cases);
}
'''


def main():
    with tempfile.TemporaryDirectory(prefix="frame-callbacks-") as tmp:
        source, binary = Path(tmp) / "test.c", Path(tmp) / "test"
        source.write_text(resolve_includes(HARNESS))
        separate = Path(tmp) / "separate.c"
        separate.write_text(resolve_includes(SEPARATE))
        subprocess.run(["cc", "-std=gnu99", "-O2", "-Wall", "-Wextra", "-Werror",
                        "-no-pie", "-fno-strict-aliasing", "-fsanitize=undefined",
                        "-fno-sanitize-recover=all", "-I", str(ROOT), "-I", str(ROOT / "include"),
                        str(source), str(separate), "-o", str(binary)], check=True)
        subprocess.run([str(binary)], check=True)


if __name__ == "__main__":
    main()
