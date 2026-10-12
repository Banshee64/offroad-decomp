#!/usr/bin/env python3
"""Check exact HUD command builders and numeric composition with boundary stubs."""
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
DRAW = r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#define OFFROAD_HOST_TEST
#include "src/c_targets/func_8003A9D8.c"
#include "src/c_targets/func_8003AB20.c"
#include "src/c_targets/func_80039AF4.c"
#include "src/c_targets/func_80039BA4.c"
#include "src/c_targets/func_80039C54.c"
u32 D_80103370,D_8010220C,D_80096410,D_800969F0;
volatile u32 D_800969F4,D_800969F8,D_800969FC,D_80096A00,D_80096A04;
volatile u32 D_80096A08,D_80096A0C,D_80096A10,D_80096A14,D_80096A18;
volatile u32 D_80096A1C,D_80096A20,D_80096A24,D_80096A28;
static u32 expected[15],expected_cursor,expected_y;
static int mutate,calls,cases;
void func_80015160(volatile void *command) {
    assert(command==&D_800969F0);
    u32 actual[]={D_800969F0,D_800969F4,D_800969F8,D_800969FC,D_80096A00,
        D_80096A04,D_80096A08,D_80096A0C,D_80096A10,D_80096A14,D_80096A18,
        D_80096A1C,D_80096A20,D_80096A24,D_80096A28};
    for(int i=0;i<15;i++) assert(actual[i]==expected[i]);
    assert(D_8010220C==expected_cursor && D_80096410==expected_y);
    if(mutate) D_8010220C=UINT32_MAX;
    calls++;
}
static u32 seed=0x934D12;
static u32 random32(void) { seed=seed*1664525u+1013904223u;return seed; }
static void run(int native,u32 *d,u32 x,u32 y,u32 w,u32 h,u32 texels,u32 palettes,u32 mode,int m) {
    mutate=m;calls=0;D_80103370=mode;D_8010220C=77;D_80096410=99;
    u32 right=x+(native?d[2]:w),bottom=y+(native?d[3]:h)-(u32)native;
    expected_cursor=right;expected_y=native?y:99;
    u32 far=right-(u32)native;
    expected[0]=d[0]|(mode?0x2200:0x200);expected[1]=texels+d[1]*2;
    expected[2]=x;expected[3]=y;expected[4]=far;expected[5]=y;
    expected[6]=far;expected[7]=bottom;expected[8]=x;expected[9]=bottom;
    expected[10]=d[4];expected[11]=d[4]+d[2]-1;
    expected[12]=((d[3]-1)<<8)|(d[4]+d[2]-1);
    expected[13]=((d[3]-1)<<8)|d[4];expected[14]=palettes+d[5]*128;
    if(native) func_8003AB20(d,x,y,texels,palettes);
    else func_8003A9D8(x,y,w,h,d,texels,palettes);
    assert(calls==1 && D_8010220C==(m?0:right+1));cases++;
}
static void shape(int kind,u32 offset) {
    mutate=0;calls=0;D_8010220C=expected_cursor=77;D_80096410=expected_y=99;
    for(int i=0;i<15;i++) expected[i]=0;
    expected[0]=0x2000;
    if(kind==0) {
        expected[2]=expected[8]=228;expected[4]=expected[6]=284;
        expected[3]=expected[5]=21;expected[7]=expected[9]=74;
        func_80039AF4();
    } else if(kind==1) {
        expected[2]=expected[8]=24;expected[4]=expected[6]=134;
        expected[3]=expected[5]=offset+72;expected[7]=expected[9]=offset+122;
        func_80039BA4(offset);
    } else {
        expected[2]=437;expected[8]=402;expected[4]=expected[6]=500;
        expected[3]=offset+290;expected[5]=offset+270;
        expected[7]=expected[9]=offset+370;
        func_80039C54(offset);
    }
    assert(calls==1 && D_8010220C==77);cases++;
}
int main(void) {
    const u32 edge[]={0,1,2,255,256,0x7fffffff,0x80000000,0xffffffff};
    for(int n=0;n<2;n++) for(int m=0;m<2;m++) for(int e=0;e<8;e++) for(int mode=0;mode<2;mode++) {
        u32 d[6];for(int i=0;i<6;i++) d[i]=edge[(i+e)%8];
        run(n,d,edge[e],edge[(e+1)%8],edge[(e+2)%8],edge[(e+3)%8],edge[(e+4)%8],edge[(e+5)%8],mode,m);
    }
    for(int i=0;i<4096;i++) {
        u32 d[6];for(int j=0;j<6;j++) d[j]=random32();
        u32 x=random32(),y=random32(),w=random32(),h=random32(),t=random32(),p=random32();
        run(i&1,d,x,y,w,h,t,p,(i&2)?0:7,(i>>2)&1);
    }
    for(int k=0;k<3;k++) for(int e=0;e<8;e++) shape(k,edge[e]);
    printf("HUD draw commands: %d synthetic cases passed\n",cases);
}
'''
NUMBER = r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#define OFFROAD_HOST_TEST
#include "src/c_targets/func_80039D0C.c"
volatile u32 D_8010220C,D_80096410;
u32 D_800907E4,D_80095F90,D_801ACFA0[18];
static u32 byte_offset;
static int kinds[9],values[9],want,count,cases;
static void advance(void) {
    D_8010220C+=13;D_80096410+=3;D_800907E4+=16;D_80095F90+=128;
}
void func_8003A7C4(s32 n,u32 x,u32 y,u32 t,u32 p,s32 bank) {
    assert(count<want && kinds[count]==0 && n==values[count]);
    assert(x==D_8010220C && y==D_80096410 && t==D_800907E4+byte_offset);
    assert(p==D_80095F90 && bank==20);count++;advance();
}
void func_8003A9D8(u32 x,u32 y,u32 w,u32 h,volatile u32 *d,u32 t,u32 p) {
    assert(count<want && kinds[count]==1 && w==(u32)values[count] && h==18);
    assert(d==D_801ACFA0+(w==6?6:w==4?0:12));
    assert(x==D_8010220C && y==D_80096410 && t==D_800907E4+byte_offset);
    assert(p==D_80095F90);count++;advance();
}
static void expect(int kind,int value) { kinds[want]=kind;values[want++]=value; }
static void run(u32 a,u32 b,u32 c,u32 offset) {
    want=count=0;byte_offset=offset*2;
    D_8010220C=0xfffffff8;D_80096410=0x7ffffffb;D_800907E4=0xfffffff0;D_80095F90=0xffffff80;
    expect(0,a&0xffff);expect(1,6);
    if((b&0xffff)<10) expect(0,0);
    expect(0,b&0xffff);expect(1,4);
    if((c&0xffff)<10) expect(0,0);
    expect(0,c&0xffff);expect(1,12);
    func_80039D0C(a,b,c,offset);
    assert(count==want);cases++;
}
int main(void) {
    const u32 values[]={0,1,9,10,99,65535,65536,0xffffffff};
    const u32 offsets[]={0,1,0x7fffffff,0x80000000,0xffffffff};
    for(int a=0;a<8;a++) for(int b=0;b<8;b++) for(int c=0;c<8;c++)
    for(int o=0;o<5;o++) run(values[a],values[b],values[c],offsets[o]);
    printf("HUD numeric composition: %d synthetic cases passed\n",cases);
}
'''


def main():
    with tempfile.TemporaryDirectory(prefix="hud-draw-") as tmp:
        for name, harness in (("draw", DRAW), ("number", NUMBER)):
            source, binary = Path(tmp) / (name + ".c"), Path(tmp) / name
            source.write_text(harness)
            subprocess.run(["cc", "-std=gnu99", "-O2", "-Wall", "-Wextra", "-Werror",
                            "-no-pie", "-fno-strict-aliasing", "-fsanitize=undefined",
                            "-fno-sanitize-recover=all", "-I", str(ROOT), "-I", str(ROOT / "include"),
                            str(source), "-o", str(binary)], check=True)
            subprocess.run([str(binary)], check=True)


if __name__ == "__main__":
    main()
