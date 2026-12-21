#!/usr/bin/env python3
"""Exercise matched pause dispatch, sequential menu transitions, and text overlay."""
from pathlib import Path
import subprocess
import tempfile
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules

ROOT = Path(__file__).resolve().parents[1]
SEPARATE = r'''
#define OFFROAD_HOST_TEST
#include "src/c_targets/func_8004197C.c"
#include "src/c_targets/func_80041D4C.c"
'''
HARNESS = r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#define OFFROAD_HOST_TEST
#include "src/c_targets/func_80041AC4.c"
/* func_8004197C, func_80041D4C declare these globals with different qualifiers from the other
   sources; built as a separate translation unit (as in the game). */
s32 func_8004197C(s32 mode);
void func_80041D4C(s32 mode);
s32 D_8006EC20,D_80102210;
s32 D_80102278,D_8006D0A0,D_801033E0;
u32 D_80100130;
/* PauseMenuUpdate reads gPadInputPressed (D_800903BC) from the word before
   it (gPausePlayer is 1-based; retail's 0x800903B8): pad_words[0] is that
   word, D_800903BC is pad_words + 1. */
volatile u32 pad_words[3];
__asm__(".globl D_800903BC\n.set D_800903BC, pad_words + 4");
void (*D_8006EC14)(void);
void (*D_8012C350)(void);
char D_80087970[1],D_80087978[1],D_80087984[1],D_8008798C[1],D_80087994[1],D_80087998[1];
static int events[64],want[64],count,nwant,cases,replace,overlay,draws;
static int text_group,text_selected;
static void next(void) {}
static void replacement(void) {}
static void event(int n) { assert(count<64);events[count++]=n; }
static void expect(int n) { assert(nwant<64);want[nwant++]=n; }
s32 func_80047668(u32 n) { assert(n==0x43B || n==0x42F);event(n);return 0; }
void func_80048160(void) { event(1); }
s32 func_80046C68(void) { event(2); return 0; }
void func_80030E50(void) { event(3); }
void func_80016A28(s32 n) { assert(n==0);event(4); }
s32 func_8004F6CC(s32 n) { assert(n==0);event(5);return 0; }
void func_8004F600(void) { event(6); }
void func_80043C50(void) { event(7); }
void func_80032630(void) { assert(0); }
void *func_80043E28(void (*entry)(void),u32 n) {
    assert(entry==func_80032630 && n==0xD000);event(8);
    if(replace) D_8006EC14=replacement;
    return 0;
}
void func_80053DA4(s32 n) { assert(n==1);event(9); }
s32 func_800419B8(s32 n) { event(20);return n+123; }
void func_8002FB10(s32 n) { assert(n==0 && overlay);event(30); }
void func_8002FDD0(s32 x,s32 y,const char *text) {
    const char *strings[2][3]={{D_80087970,D_80087978,D_80087984},
                              {D_8008798C,D_80087994,D_80087998}};
    assert(draws<3 && x==256 && y==170+draws*30);
    assert(text==strings[text_group][draws]);
    assert(D_801033E0==((draws==text_selected)?32:0));
    event(31+draws++);
}
static void check(void) {
    assert(count==nwant);
    for(int i=0;i<count;i++) assert(events[i]==want[i]);
    cases++;
}
static u32 mask(int n) { return (n&1?4:0)|(n&2?32:0)|(n&4?0x02000000:0)|(n&8?0x04000000:0); }
static void run(int p,int selection,int input,int neutral,int repl) {
    overlay=0;replace=repl;count=nwant=0;
    D_8006EC20=p;D_80102278=selection;D_80102210=99;
    pad_words[0]=mask(neutral);pad_words[1]=pad_words[2]=mask(input);
    D_8006EC14=next;D_8012C350=0;
    int rp=p,rs=selection,restarted=0;
    if(rp>=0) {
        u32 first=pad_words[rp];
        if(first&36) {
            if(rs==1) { rs=2;expect(0x43B); }
            else if(rs==2) { rs=0;expect(0x43B); }
            else if(rs==3) {
                int seq[]={1,2,3,4,5,6,4,5,6,7,8};
                for(int i=0;i<11;i++) expect(seq[i]);
                restarted=1;rp=0;
            } else { expect(9);rp=0; }
        }
        u32 buttons=pad_words[rp];
        if((buttons&0x02000000) && rs==0) { expect(0x42F);rs=1; }
        if((buttons&0x04000000) && rs==1) { expect(0x42F);rs=0; }
        if((buttons&0x02000000) && rs==2) { expect(0x42F);rs=3; }
        if((buttons&0x04000000) && rs==3) { expect(0x42F);rs=2; }
    }
    assert(func_80041AC4()==rp);check();
    assert(D_8006EC20==rp && D_80102278==rs && D_80102210==(restarted?2:99));
    assert(D_8012C350==(restarted?(repl?replacement:next):0));
}
int main(void) {
    for(int p=-1;p<=2;p++) for(int s=-1;s<=4;s++) for(int i=0;i<16;i++)
    for(int n=0;n<16;n++) for(int r=0;r<2;r++) run(p,s,i,n,r);
    for(int p=-1;p<=2;p++) for(int mode=-1;mode<=1;mode++) for(int axis=0;axis<2;axis++)
    for(int s=-1;s<=4;s++) for(int f=0;f<8;f++) {
        overlay=1;count=nwant=draws=0;
        D_8006EC20=p;D_8006D0A0=axis;D_80102278=s;D_801033E0=77;D_80100130=f;
        int render=p>0 && (!mode || axis!=p-1) && s>=0 && s<4;
        if(p>0) expect(30);
        if(render) { expect(31);expect(32);expect(33); }
        text_group=s/2;text_selected=(s&1)?2:1;
        func_80041D4C(mode);check();
        assert(D_80100130==(u32)(p>0?f|4:f));
        assert(D_801033E0==(p<=0?77:render && (s&1)?32:0));
    }
    for(int m=-2;m<3;m++) {
        count=nwant=0;D_8006EC20=0;expect(20);
        assert(func_8004197C(m)==m+123);check();
        count=nwant=0;D_8006EC20=-1;
        assert(func_8004197C(m)==-1);check();
    }
    printf("Pause state: %d synthetic cases passed\n",cases);
}
'''


def main():
    with tempfile.TemporaryDirectory(prefix="pause-state-") as tmp:
        source, binary = Path(tmp) / "test.c", Path(tmp) / "test"
        source.write_text(resolve_includes(HARNESS))
        separate = source.with_name("separate.c")
        separate.write_text(resolve_includes(SEPARATE))
        subprocess.run(["cc", "-std=gnu99", "-O2", "-Wall", "-Wextra", "-Werror",
                        "-no-pie", "-fno-strict-aliasing", "-fsanitize=undefined",
                        "-fno-sanitize-recover=all", "-I", str(ROOT), "-I", str(ROOT / "include"),
                        str(source), str(separate), "-o", str(binary)], check=True)
        subprocess.run([str(binary)], check=True)


if __name__ == "__main__":
    main()
