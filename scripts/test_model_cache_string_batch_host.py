#!/usr/bin/env python3
"""Behavioral checks for matching model/cache/string/video C, with stubbed callees."""
import argparse
from pathlib import Path
import subprocess
import tempfile
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import function_source, resolve_includes, mutate  # functions merged into modules

ROOT = Path(__file__).resolve().parents[1]
PRELUDE = r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <limits.h>
#define OFFROAD_HOST_TEST
static unsigned seed=0x23014;
static unsigned random32(void) { seed=seed*1664525u+1013904223u; return seed; }
'''
STRINGS = r'''
#include "src/c_targets/func_80030CDC.c"
#include "src/c_targets/func_80030D0C.c"
#include "src/c_targets/func_80030D4C.c"
#include "src/c_targets/func_80030D98.c"
int main(void) {
    char source[128],actual[256],expected[256];
    for(int t=0;t<4096;t++) {
        unsigned len=t%128,count=t%130,prefix=t%17;
        for(unsigned i=0;i<len;i++) source[i]=(char)(1+random32()%255);
        source[len]=0;
        assert(func_80030D98(source)==(int)len);
        memset(actual,0x67,sizeof actual); memcpy(expected,actual,sizeof actual);
        memcpy(expected+1,source,len+1);func_80030CDC(actual+1,source);
        assert(!memcmp(actual,expected,sizeof actual));
        memset(actual,0x67,sizeof actual); memcpy(expected,actual,sizeof actual);
        unsigned n=count<len?count:len;
        memcpy(expected+1,source,n);expected[1+n]=0;
        func_80030D0C(actual+1,source,count);
        assert(!memcmp(actual,expected,sizeof actual));
        memset(actual,0x67,sizeof actual);actual[1+prefix]=0;
        memcpy(expected,actual,sizeof actual);memcpy(expected+1+prefix,source,len+1);
        func_80030D4C(actual+1,source);assert(!memcmp(actual,expected,sizeof actual));
    }
    char out[3]={1,2,3};func_80030D0C(out+1,0,0);
    assert(out[0]==1 && out[1]==0 && out[2]==3);
    puts("Strings: 16385 cases passed");
}
'''
# The query functions read the shared Racer records at D_80103BF0; each is
# built as its own translation unit, as in the game.
QUERIES_UNITS = ['#define OFFROAD_HOST_TEST\n#include "src/c_targets/func_%s.c"\n' % f
                 for f in ("800323F4", "8003249C", "80032560", "8003260C")]
QUERIES = r'''
#include "offroad_racer.h"
s32 func_800323F4(s32 threshold);
s32 func_8003249C(s32 lower, s32 upper);
s32 func_80032560(s32 threshold);
s32 func_8003260C(s32 threshold);
s32 D_80102210,D_800D5310[8],D_80101B1C;
Racer D_80103BF0[8];
Racer *D_80105FA8[8];
static Racer byPlace[8];
int main(void) {
    static const s32 edges[]={INT_MIN,-1,0,1,INT_MAX};
    for(int t=0;t<8192;t++) {
        s32 lower=(t%3)?(s32)random32():edges[t%5];
        s32 upper=(t%4)?(s32)random32():lower;
        for(int i=0;i<8;i++) {
            D_80103BF0[i].flags=random32();
            D_80103BF0[i].section=(t%3)?(s32)random32():lower;
            D_80103BF0[i].progress=(t%3)?(s32)random32():lower;
            D_80105FA8[i]=&byPlace[i];byPlace[i].section=edges[(t+i)%5];
        }
        D_80102210=t%4-1;D_800D5310[0]=t%8;D_80101B1C=t%11-2;
        int a=0,b=0,c=0;
        for(int i=0;i<8;i++) {
            int selected=D_80102210==1?i==D_800D5310[0]:
                i<D_80101B1C && (D_80103BF0[i].flags&1);
            if(selected) {
                a|=D_80103BF0[i].progress>lower;
                b|=D_80103BF0[i].progress>lower && D_80103BF0[i].progress<upper;
                c|=D_80103BF0[i].section>=lower;
            }
        }
        assert(func_800323F4(lower)==a && func_8003249C(lower,upper)==b);
        assert(func_80032560(lower)==c);
        D_80101B1C=t%8+1;
        assert(func_8003260C(lower)==(lower<byPlace[t%8].section));
    }
    puts("Signed model queries: 32768 cases passed");
}
'''
LOOKUP = r'''
#include "src/c_targets/func_8003142C.c"
s32 D_8006DA10,D_800D5310[8];
Racer D_80103BF0[9];
_Static_assert(sizeof(Racer)==189*4,"racer record size");
int main(void) {
    for(int t=0;t<4096;t++) {
        D_8006DA10=t%11-2;
        for(int i=0;i<8;i++)D_800D5310[i]=random32()%8;
        int id=t%9,expected=0;
        for(int i=0;i<D_8006DA10;i++)if(D_800D5310[i]==id){expected=i;break;}
        assert(func_8003142C(D_80103BF0+id)==expected);
    }
    puts("Model lookup: 4096 cases passed");
}
'''
# func_80031054 views the load table and spawned objects as structs; it is
# built as its own translation unit against the word views below.
CACHE_UNITS = ['#define OFFROAD_HOST_TEST\n#include "src/c_targets/func_80031054.c"\n']
CACHE = r'''
#include "offroad_types.h"
void func_80031054(u32 *ids, s32 count);
u32 D_8006E190[12*4],D_8006D9E8[4];
__asm__(".globl D_8006E194\n.set D_8006E194,D_8006E190+4\n"
        ".globl D_8006E198\n.set D_8006E198,D_8006E190+8\n"
        ".globl D_8006E19C\n.set D_8006E19C,D_8006E190+12");
u32 *D_80096A50[8];
static u32 ids[8],objects[8][24],expected[8][24],table[48];
static int total,phase,allocated,loads,extras,zero_output;
void func_80044410(void) {
    assert(phase++==0);
    for(int i=0;i<12;i++)assert(D_8006E190[i*4+3]==0);
}
void func_80040E60(void) {
    if(phase==1)phase=2;
    else {assert(phase==2 && allocated==(total>0?total:0));phase=3;}
}
void func_80040E84(u32 id) {
    if(phase==2)assert(id==ids[allocated]);
    else {assert(phase==3 && extras<4 && id==D_8006D9E8[extras]);extras++;}
}
u32 *func_80044598(u32 asset) {
    assert(phase==2 && allocated<8 && asset==table[ids[allocated]*4]);
    return objects[allocated++];
}
u32 func_80040DE8(u32 asset,u32 *output) {
    u32 id=ids[allocated-1];assert(asset==table[id*4+1] && output==D_8006E190+id*4+3);
    loads++;*output=zero_output?0:0x4000+id;return 0x9000+id;
}
int main(void) {
    for(int t=0;t<2048;t++) {
        total=t%11-2;zero_output=t&1;phase=allocated=loads=extras=0;
        for(int i=0;i<48;i++)table[i]=D_8006E190[i]=random32();
        for(int i=0;i<12;i++)table[i*4+3]=0;
        for(int i=0;i<4;i++)D_8006D9E8[i]=i+8;
        int expected_loads=0;
        for(int i=0;i<8;i++) {
            ids[i]=random32()%12;D_80096A50[i]=0;
            for(int j=0;j<24;j++)objects[i][j]=expected[i][j]=random32();
            if(i<total) {
                u32 id=ids[i];
                if(!table[id*4+3]) {expected_loads++;table[id*4+2]=0x9000+id;table[id*4+3]=zero_output?0:0x4000+id;}
                expected[i][19]=table[id*4+2];expected[i][20]=table[id*4+3];
                expected[i][6]=((u32)i<<16)|0x2000;expected[i][7]=id;expected[i][8]=0;
            }
        }
        func_80031054(total>0?ids:0,total);
        assert(phase==3 && loads==expected_loads && extras==(total<0?0:total<4?total:4));
        assert(!memcmp(table,D_8006E190,sizeof table));assert(!memcmp(objects,expected,sizeof objects));
        for(int i=0;i<8;i++)assert(D_80096A50[i]==(i<total?objects[i]:0));
    }
    puts("Object cache/callback order: 2048 cases passed");
}
'''
COUNTERS = r'''
#include "src/c_targets/func_80033348.c"
s32 D_80082734;
s32 D_8009615C,D_800D4264,D_8012C268,D_80101F58,D_8012C2E0;
static u32 a,b,c,total;static int calls;
void func_80048410(s32 command) {
    assert(calls++==0 && command==(D_80082734?0x6C:0x6A));
    assert((u32)D_8012C268==a && (u32)D_80101F58==b && (u32)D_8009615C==total);
    a^=0xAB;b^=0xDE;D_8012C268=a;D_80101F58=b;
}
void func_80048408(s32 command,s32 value) {
    assert(command==0xF4+calls);
    assert((u32)D_8009615C==(D_80082734?total:a+b));
    assert((u32)value==(calls==1?a:calls==2?c:b));
    if(calls==1) {c^=0x35;D_8012C2E0=c;}
    calls++;
}
int main(void) {
    for(int t=0;t<4096;t++) {
        D_80082734=t%3-1;calls=0;
        a=D_8012C268=random32();b=D_80101F58=random32();c=D_8012C2E0=random32();
        total=D_8009615C=random32();D_800D4264=random32();
        int accepted=D_80082734 || (s32)total>=(s32)D_800D4264;
        if(accepted && !D_80082734) {a-=D_800D4264;if((s32)a<0){b+=a;a=0;}}
        assert(func_80033348()==accepted && calls==(accepted?4:0));
        assert((u32)D_8012C268==a && (u32)D_80101F58==b && (u32)D_8012C2E0==c);
    }
    puts("Counter deduction/display dispatch: 4096 cases passed");
}
'''
VIDEO = r'''
#include "src/c_targets/func_8004F8E0.c"
volatile s32 D_8012C220,D_801067CC; /* gFbDrawing, gFbWaiting: volatile in boot.c */
s32 D_80084A00,D_80100138,D_80000300,D_800963D8;
u32 D_8006D0C4,D_800971A0,D_8009698C,D_80097134,D_800928D0;
/* VideoOnDpDone/VideoOnPreNmi write words inside the three OSViMode tables. */
OSViMode D_80084D40, D_800851A0, D_80085600;
#define D_80084D5C D_80084D40.comRegs.hStart
#define D_80084D60 D_80084D40.comRegs.xScale
#define D_8008561C D_80085600.comRegs.hStart
#define D_80085620 D_80085600.comRegs.xScale
#define D_800851BC D_800851A0.comRegs.hStart
#define D_800851C0 D_800851A0.comRegs.xScale
#define D_800851CC D_800851A0.fldRegs[0].yScale
#define D_800851D0 D_800851A0.fldRegs[0].vStart
Framebuffer D_800971A8[8]; /* {address, free}; -m32: address holds a pointer */
static u32 expected[9],saved[4],mode;static int calls,change,region,frame;
void func_8005DF50(u32 arg) {
    assert(calls++==0 && arg==mode && D_80100138==1);
    assert(D_8012C220==-1 && D_801067CC==frame);
    D_80000300=region;D_8012C220=7;
}
void func_8005E400(u8 arg) {assert(calls++==1 && arg==0 && D_80084A00==0 && D_800963D8==1);}
void func_8005E0C0(void *arg) {assert(calls++==(change?2:0) && arg==(void *)(uintptr_t)D_800971A8[frame].address);}
void func_8004FE60(void) {assert(calls++==(change?3:1));}
int main(void) {
    for(int t=0;t<2048;t++) {
        u32 v[9];for(int i=0;i<9;i++)expected[i]=v[i]=random32();
        D_80084D60=v[0];D_80084D5C=v[1];D_80085620=v[2];D_8008561C=v[3];
        D_800851C0=v[4];D_800851BC=v[5];D_800851CC=v[6];D_800851D0=v[7];
        D_800971A0=saved[0]=random32();D_8009698C=saved[1]=random32();
        D_80097134=saved[2]=random32();D_800928D0=saved[3]=random32();
        calls=0;change=t&1;region=(t/2)%5;frame=t%8;
        D_80084A00=change;D_80000300=99;D_8012C220=frame;
        D_80100138=17;D_800963D8=19;mode=D_8006D0C4=random32();
        for(int i=0;i<8;i++){D_800971A8[i].address=(u32)(uintptr_t)&D_800971A8[i];D_800971A8[i].free=0;}
        if(change) {
            int i=region==1?0:region==2?2:4;
            saved[0]=v[i];saved[1]=v[i+1];expected[i]=0x21A;expected[i+1]+=0xFFFF0;
            if(i==4){saved[2]=v[6];saved[3]=v[7];expected[6]=0x358;expected[7]=0x320258;}
        }
        func_8004F8E0();
        assert(calls==(change?4:2) && D_801067CC==frame);
        assert(D_8012C220==(change?7:-1));
        assert(D_80100138==(change?1:17) && D_800963D8==(change?1:19));
        u32 actual[]={D_80084D60,D_80084D5C,D_80085620,D_8008561C,D_800851C0,D_800851BC,D_800851CC,D_800851D0};
        assert(!memcmp(actual,expected,sizeof actual));
        assert(D_800971A0==saved[0] && D_8009698C==saved[1] && D_80097134==saved[2] && D_800928D0==saved[3]);
    }
    puts("Video mode/framebuffer dispatch: 2048 cases passed");
}
'''


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--draft", action="store_true")
    args = parser.parse_args()
    directory = "src/nonmatching/state" if args.draft else "src/c_targets"
    with tempfile.TemporaryDirectory(prefix="model-cache-string-") as tmp:
        def run(name, harness, mutation=None, units=(), flags=()):
            harness = harness.replace("src/c_targets", directory)
            units = [unit.replace("src/c_targets", directory) for unit in units]
            if mutation and directory == "src/c_targets":
                anchor = f'"src/c_targets/func_{mutation[0]}.c"'
                if anchor in harness:
                    harness = mutate(harness, f"func_{mutation[0]}", *mutation[1:])
                units = [mutate(unit, f"func_{mutation[0]}", *mutation[1:]) if anchor in unit else unit
                         for unit in units]
            elif mutation:
                function, old, new = mutation
                path = f"{directory}/func_{function}.c"
                source = (ROOT / path).read_text()
                assert source.count(old) == 1
                changed = Path(tmp) / (name + "_mutation.c")
                changed.write_text(resolve_includes(source.replace(old, new)))
                harness = harness.replace(f'"{path}"', f'"{changed}"')
                units = [unit.replace(f'"{path}"', f'"{changed}"') for unit in units]
            path, binary = Path(tmp) / (name + ".c"), Path(tmp) / name
            path.write_text(resolve_includes(PRELUDE + harness))
            separate = [Path(tmp) / f"{name}_unit{i}.c" for i in range(len(units))]
            for unit, text in zip(separate, units):
                unit.write_text(resolve_includes(text))
            # Retail adds and subtracts the s32 counters with addu/subu, which
            # wrap; give C the same semantics.
            subprocess.run(["cc", *flags, "-std=gnu99", "-O2", "-Wall", "-Wextra", "-Werror",
                            "-no-pie", "-fno-strict-aliasing", "-fwrapv", "-fsanitize=undefined",
                            "-fno-sanitize-recover=all", "-I", str(ROOT), "-I", str(ROOT / "include"),
                            str(path), *map(str, separate), "-o", str(binary)], check=True)
            result = subprocess.run([str(binary)], cwd=tmp, capture_output=bool(mutation), text=True)
            if mutation:
                assert result.returncode != 0 and "Assertion" in result.stderr, (name, result.stderr)
            else:
                result.check_returncode()

        for name, harness in (("strings", STRINGS), ("counters", COUNTERS)):
            run(name, harness)
        # gFramebuffers holds u32 addresses, so the video unit is 32-bit.
        run("video", VIDEO, flags=("-m32",))
        # Racer holds pointers, so its retail 189-word size holds only on a
        # 32-bit build.
        run("lookup", LOOKUP, flags=("-m32",))
        # func_80031054 spawns RacerBody objects over the u32 word views.
        run("cache", CACHE, units=CACHE_UNITS, flags=("-m32",))
        run("queries", QUERIES, units=QUERIES_UNITS)
        run("strict_bound", QUERIES, ("80032560", "gRacers[gPlayerRacers[0]].section >= threshold",
                                      "gRacers[gPlayerRacers[0]].section > threshold"), QUERIES_UNITS)
        run("cache_stride", CACHE, ("80031054", "gTruckModels[i].imageBase = 0;", "gTruckModels[i].paletteBase = 0;"),
            CACHE_UNITS, flags=("-m32",))
        run("region_select", VIDEO, ("8004F8E0", "osTvType == 2", "osTvType == 3"), flags=("-m32",))
        run("alternate_command", COUNTERS, ("80033348", "ArcadeStubCount(AUDIT_FREE_PLAY_CREDITS)", "ArcadeStubCount(AUDIT_PAID_CREDITS)"))
        print("61441 cases passed; all 4 deliberate mutations rejected")


if __name__ == "__main__":
    main()
