#!/usr/bin/env python3
"""Synthetic behavior checks for the remap/display matching batch; callees are stubs."""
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
#include <string.h>
#include <stdio.h>
#include <limits.h>
#define OFFROAD_HOST_TEST
static unsigned seed=0x23509;
static unsigned random32(void){seed=seed*1664525u+1013904223u;return seed;}
'''
GLYPH = r'''
#include "src/c_targets/func_80030DC0.c"
s32 glyph_map[256];
__asm__(".globl D_801A9DC8\n.set D_801A9DC8,glyph_map+512");
TextGlyph *D_801037B8;float D_8006D9A8;
static s32 metrics[512];
int main(void){
    unsigned char text[65];D_801037B8=(TextGlyph *)metrics;
    for(int t=0;t<2048;t++){
        int len=t%65;u32 expected=0;
        for(int i=0;i<256;i++){glyph_map[i]=(random32()>>16)%256;metrics[i*2]=123;metrics[i*2+1]=(s32)(random32()%1000)-500;}
        D_8006D9A8=(float)(t%17-8)*0.125f;
        for(int i=0;i<len;i++){
            text[i]=1+random32()%255;
            int index=text[i]<128?text[i]:(int)text[i]-256;
            float product=D_8006D9A8*(float)metrics[2*glyph_map[128+index]+1];
            float rounded=product+1.5f;expected+=(s32)rounded;
        }
        text[len]=0;assert(func_80030DC0(text)==expected);
    }
    puts("Glyph widths: 2048 cases passed");
}
'''
REMAP = r'''
#include "src/c_targets/func_8003149C.c"
s32 D_8006D9E8[8],D_800876B4[8],D_800D5310[8],D_80096168[8];
u32 D_800959B0[8],D_80096378[8];
s32 D_8006DA10,D_8008274C,D_800D5920,D_80105D98[8],D_800873F0[16];
s16 D_8006DA14;volatile u32 D_801021FC[4];s32 D_8009632C,D_80101B1C,D_800971C8;
static int calls,change,new_count,new_offset;static u32 arguments[8];
void func_80048410(s32 arg){
    assert(calls<8 && (u32)arg==arguments[calls]);
    if(calls++==0 && change){D_8006DA10=new_count;D_8008274C=new_offset;}
}
int main(void){
    for(int t=0;t<2048;t++){
        u32 ids[8],flags[8],mapped[8];s32 selected[8];
        D_8006DA10=t%6-1;D_8008274C=t%2;D_800D5920=(t/2)%2;D_8006DA14=t%4;
        for(int i=0;i<16;i++)D_800873F0[i]=(s32)(random32()%7)-2;
        for(int i=0;i<4;i++)D_801021FC[i]=random32();
        for(int i=0;i<8;i++){
            ids[i]=D_8006D9E8[i]=random32();flags[i]=D_800959B0[i]=random32();
            D_800876B4[i]=random32();D_80096378[i]=random32()%8;D_80096168[i]=random32()%8;
            mapped[i]=D_800D5310[i]=random32()%8;selected[i]=D_80105D98[i]=random32()%3;
        }
        for(int i=0;i<4;i++){ids[i]=D_800876B4[i];flags[i]=0;}
        int count=D_8006DA10,offset=D_8008274C,want=0;
        change=t%3==0;new_count=t%2?1:4;new_offset=4;
        for(int i=0;i<count;i++){
            ids[offset+i]=D_800876B4[D_80096378[D_80096168[i]]];
            flags[offset+i]=(u32)(offset+i)|0xB0000000;
            if(D_800D5920 && D_800873F0[(D_801021FC[D_8006DA14]&0x3C00)>>10]<3)selected[i]=0;
            if(selected[i]==1)flags[offset+i]|=0x40000000;
            arguments[want++]=D_800876B4[D_80096378[mapped[i]]]+0x9C;
            if(i==0 && change){count=new_count;offset=new_offset;}
            mapped[i]=offset+i;
        }
        calls=0;func_8003149C();assert(calls==want);
        assert(!memcmp(ids,D_8006D9E8,sizeof ids) && !memcmp(flags,D_800959B0,sizeof flags));
        assert(!memcmp(mapped,D_800D5310,sizeof mapped) && !memcmp(selected,D_80105D98,sizeof selected));
        assert(D_8009632C==count && D_80101B1C==(count==2?2:8) && D_800971C8==D_80101B1C);
    }
    puts("Model remapping/live count and offset: 2048 cases passed");
}
'''
DISPLAY = r'''
#include "src/c_targets/func_80033438.c"
GameTask *D_80106000;s32 D_8015E638,D_80105EE0,D_800969AC;u32 D_80105D80,D_80100130;char *D_80088298;
char D_800877E8[8],D_800877F0[8];float D_8006D9A8;
static u32 contexts[3][10],expected[3][10],flags;static int calls,enabled;
void func_8002FB10(s32 mode){
    if(mode){assert(calls++==0);D_80106000=(GameTask *)contexts[1];D_80100130=flags;}
    else {assert(calls++==2);D_80100130^=0x20;flags^=0x20;}
}
void func_80030B00(s32 x,s32 y,s32 val,const char *text){
    assert(calls++==1 && x==D_8015E638 && y==D_80105EE0 && (u32)val==contexts[1][6] && text==D_80088298);
    flags|=D_80105D80;assert(D_80100130==flags && D_8006D9A8==0.8125f);
}
void func_8002FDD0(s32 x,s32 y,const char *text){
    assert(x==366 && D_8006D9A8==1.5f && D_80100130==(flags|4));
    assert(calls==3?y==114 && text==D_800877E8:y==166 && text==D_800877F0);
    if(calls++==4)D_80106000=(GameTask *)contexts[2];
}
void func_80043EBC(u32 callback,s32 delay){
    assert(delay==1 && callback==contexts[enabled?2:0][1]);
    assert(calls++==(enabled?5:0));
}
int main(void){
    for(int t=0;t<2048;t++){
        for(int i=0;i<3;i++)for(int j=0;j<10;j++)contexts[i][j]=random32();
        contexts[0][5]=(u32)(t%3-1);enabled=(s32)contexts[0][5]>0;
        memcpy(expected,contexts,sizeof contexts);D_80106000=(GameTask *)contexts[0];
        D_80100130=flags=random32();D_8006D9A8=-3;D_800969AC=random32();
        D_8015E638=random32();D_80105EE0=random32();D_80105D80=random32();D_80088298=(char *)(uintptr_t)random32();
        if(enabled){expected[2][5]-=D_800969AC;if((s32)expected[2][5]<0)expected[2][5]=0;}
        calls=0;func_80033438();assert(calls==(enabled?6:1));
        assert(!memcmp(expected,contexts,sizeof contexts));
        assert(D_80100130==(enabled?(flags&~4u):flags) && D_8006D9A8==(enabled?1.0f:-3.0f));
    }
    puts("Display sequence/context rereads/timer: 2048 cases passed");
}
'''
COUNTER = r'''
#include "src/c_targets/func_80033584.c"
/* Types follow func_80033584's declarations (signed counters; -fwrapv models
   the target's wrapping addu/multu). */
s32 D_8009615C,D_800D4264,D_8012C2E0,D_8012C268,D_80101F58;
s32 *D_80082730,D_80097168[4];GameTask *D_80106000;s16 D_8006DA14;
#define U(x) ((u32)(x))
static u32 params[10],context[8],child[8],a,b,c,total,bonus[4];static int calls,child_present;
void func_80048410(s32 command){
    if(calls==0){
        assert(command==0x6A && U(D_8012C268)==a && U(D_80101F58)==b && U(D_8012C2E0)==c && U(D_8009615C)==total);
        a^=0x19;b^=0x27;c^=0x53;D_8012C268=a;D_80101F58=b;D_8012C2E0=c;
        params[5]^=0x17;total=(a+b)*params[5]+c;
    }else assert(calls==4 && command==0x6D);
    calls++;
}
void func_80048408(s32 command,s32 value){
    assert(command==0xF4+calls && U(value)==(calls==1?a:calls==2?c:b) && U(D_8009615C)==total);
    if(calls==1){c^=0x66;D_8012C2E0=c;}calls++;
}
s32 func_80047668(u32 command){
    assert(calls++==5 && command==0x43B);
    for(int i=0;i<4;i++)assert(U(D_80097168[i])==bonus[i]);
    context[6]=child_present?(u32)(uintptr_t)child:0;
    return 0;
}
int main(void){
    D_80082730=(s32 *)params;D_80106000=(GameTask *)context;
    for(int t=0;t<2048;t++){
        a=D_8012C268=random32();b=D_80101F58=random32();c=D_8012C2E0=random32();
        total=D_8009615C=random32();D_800D4264=random32();params[5]=random32();
        D_8006DA14=t%4;child_present=t&1;child[5]=0xABCD;context[6]=0;
        for(int i=0;i<4;i++)bonus[i]=D_80097168[i]=random32();
        int accepted=(s32)total>=D_800D4264;
        if(accepted){
            c-=U(D_800D4264);
            if((s32)c<0){a--;if((s32)a<0){b+=a;a=0;}c+=params[5];}
            bonus[D_8006DA14]+=20;
        }
        calls=0;assert(func_80033584()==accepted && calls==(accepted?6:0));
        assert(U(D_8012C268)==a && U(D_80101F58)==b && U(D_8012C2E0)==c && U(D_8009615C)==total);
        assert(child[5]==(accepted && child_present?0u:0xABCDu));
    }
    puts("Counter borrow/display/child dispatch: 2048 cases passed");
}
'''
INIT = r'''
#include "src/c_targets/func_8003371C.c"
/* Separate test symbols avoid conflicting volatile declarations in one translation unit. */
extern u32 *wrapper_context;extern void wrapper_callback(u32 callback,s32 delay);
#define D_80106000 wrapper_context
#define func_80043EBC wrapper_callback
#include "src/c_targets/func_800336E8.c"
#undef D_80106000
#undef func_80043EBC
/* func_8003371C sees the task as a ContinueCtx (32-bit layout: built with -m32). */
s32 *D_80082730;GameTask *D_80106000;
s32 D_8012C268,D_80101F58;
s32 D_80101D58,D_8009615C,D_800D4264;u32 *wrapper_context;
static u32 params[10],context[10],expected[10];static int calls;
void func_80033794(void){}
void func_80043EBC(u32 callback,s32 delay){assert(calls++==0 && callback==(u32)(uintptr_t)func_80033794 && delay==1);}
void wrapper_callback(u32 callback,s32 delay){assert(calls++==1 && callback==context[1] && delay==-1);}
int main(void){
    D_80082730=(s32 *)params;D_80106000=(GameTask *)context;wrapper_context=context;
    for(int t=0;t<2048;t++){
        for(int i=0;i<10;i++)expected[i]=context[i]=random32();
        params[9]=random32();D_8012C268=random32();D_80101F58=random32();
        expected[5]=D_8012C268+D_80101F58;expected[6]=20;calls=0;
        func_8003371C();assert((u32)D_80101D58==UINT_MAX && (u32)D_8009615C==expected[5] && (u32)D_800D4264==params[9]);
        assert(!memcmp(expected,context,sizeof context));func_800336E8();assert(calls==2);
    }
    puts("Counter initialization and continuation wrapper: 4096 cases passed");
}
'''
CONSTRUCTOR = r'''
/* func_8003BDAC uses the Particle/ParticleSprite types over u32 words (32-bit
   layout), so this harness is built with -m32. */
#include "src/c_targets/func_8003BDAC.c"
Particle *D_800928E4,*D_80106720;s32 D_80096A34;u16 D_80102208;
static struct {Particle link;u32 guard[2];} slot;
static Particle next,*old_head;
static u32 object[24],owner[24],expected[24],result_value,flags;static s32 old_count;static u16 serial;static int calls;
AnimState *func_800041AC(SceneObject *arg,s32 *value){
    assert(calls++==0 && (u32 *)arg==object && (u32)(uintptr_t)value==expected[21]);
    assert(slot.link.next==old_head && (u32 *)slot.link.sprite==object && D_800928E4==&next);
    assert(D_80106720==&slot.link && D_80096A34==(s32)((u32)old_count+1) && D_80102208==(u16)(serial+1));
    assert(object[6]==(((u32)serial<<16)|flags|0x1000) && !object[15] && !object[17]);
    owner[10]^=0x55;owner[11]^=0x66;object[21]^=0x77;return (AnimState *)(uintptr_t)result_value;
}
int main(void){
    for(int t=0;t<2048;t++){
        for(int i=0;i<24;i++){object[i]=expected[i]=random32();owner[i]=random32();}
        D_800928E4=&slot.link;slot.link.next=&next;slot.link.sprite=(ParticleSprite *)(uintptr_t)random32();slot.guard[0]=31;slot.guard[1]=37;
        old_head=D_80106720=(Particle *)(uintptr_t)random32();old_count=D_80096A34=t%4?(s32)random32():-1;serial=D_80102208=t%2?65535:random32();
        flags=random32();result_value=random32();calls=0;
        assert(func_8003BDAC((ParticleSprite *)object,(SceneObject *)owner,flags)==&slot.link && calls==1);
        expected[6]=((u32)serial<<16)|flags|0x1000;expected[15]=expected[17]=0;
        expected[22]=result_value;expected[21]^=0x77;expected[2]=(u32)(uintptr_t)owner;
        expected[10]=owner[10];expected[11]=owner[11];
        assert(!memcmp(expected,object,sizeof object) && slot.guard[0]==31 && slot.guard[1]==37);
    }
    puts("Shared slot constructor/serial wrap/callback: 2048 cases passed");
}
'''
TRANSITIONS = r'''
/* The release tasks use ObjReleaseCtx/SceneObject over u32 words (32-bit
   layout), so this harness is built with -m32. */
#include "src/c_targets/func_8002EAC0.c"
#include "src/c_targets/func_8002EB28.c"
GameTask *D_80106000;u32 D_8007F96C;
static u32 object[24],context[10],expected[24],context_expected[10];static int calls;
void func_8002EB90(void){}
void func_80043EBC(u32 callback,s32 delay){assert(callback==(u32)(uintptr_t)func_8002EB90 && delay==1);calls++;}
int main(void){
    D_80106000=(GameTask *)context;
    for(int t=0;t<2048;t++)for(int variant=0;variant<2;variant++){
        for(int i=0;i<24;i++)expected[i]=object[i]=random32();
        for(int i=0;i<10;i++)context_expected[i]=context[i]=random32();
        context_expected[5]=context[5]=(u32)(uintptr_t)object;D_8007F96C=random32();
        expected[5]&=~D_8007F96C;expected[22]=0;context_expected[6]=variant?256:128;context_expected[7]=object[8];
        calls=0;if(variant)func_8002EB28();else func_8002EAC0();
        assert(calls==1 && !memcmp(expected,object,sizeof object) && !memcmp(context_expected,context,sizeof context));
    }
    puts("Paired object transition initializers: 4096 cases passed");
}
'''
TRIGGER = r'''
#include "src/c_targets/func_80019EF0.c"
s32 D_8006DA10,D_800D5310[8];Racer D_80103BF0[8];
static u32 wanted;static int calls,eligible;
s32 func_80019F80(Racer *model){assert(calls++==0 && model==&D_80103BF0[D_800D5310[wanted]]);return eligible;}
s32 func_800475FC(u32 x,u8 y,float scale,s32 index){assert(calls++==1 && x==0x123 && y==0xEF && scale==1 && (u32)index==(u32)wanted);return 0;}
int main(void){
    for(int t=0;t<2048;t++){
        wanted=t%8;D_8006DA10=(t/8)%4;eligible=(t/32)%3-1;calls=0;
        for(int i=0;i<8;i++)D_800D5310[i]=random32()%8;
        func_80019EF0(wanted);
        assert(calls==((wanted==1 && D_8006DA10==1)?0:eligible?2:1));
    }
    puts("Model-gated display trigger: 2048 cases passed");
}
'''


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--draft", action="store_true")
    args = parser.parse_args()
    directory = "src/nonmatching/state" if args.draft else "src/c_targets"
    with tempfile.TemporaryDirectory(prefix="remap-display-") as tmp:
        def run(name, harness, mutation=None):
            harness = harness.replace("src/c_targets", directory)
            if mutation and directory == "src/c_targets":
                anchor = f'"src/c_targets/func_{mutation[0]}.c"'
                if anchor in harness:
                    harness = mutate(harness, f"func_{mutation[0]}", *mutation[1:])
            elif mutation:
                function, old, new = mutation
                path = f"{directory}/func_{function}.c"
                source = (ROOT / path).read_text()
                assert source.count(old) == 1, (function, old)
                changed = Path(tmp) / (name + "_mutation.c")
                changed.write_text(resolve_includes(source.replace(old, new)))
                harness = harness.replace(f'"{path}"', f'"{changed}"')
            path, binary = Path(tmp) / (name + ".c"), Path(tmp) / name
            path.write_text(resolve_includes(PRELUDE + harness))
            subprocess.run(["cc", *(["-m32"] if name in ("constructor", "serial_increment", "transitions", "init") else []), "-std=gnu99", "-O2", "-Wall", "-Wextra", "-Werror", "-no-pie",
                            "-fno-strict-aliasing", "-ffp-contract=off", "-fwrapv", "-Wno-int-to-pointer-cast", "-Wno-pointer-to-int-cast",
                            "-fsanitize=undefined",
                            "-fno-sanitize-recover=all", "-I", str(ROOT), "-I", str(ROOT / "include"),
                            str(path), "-o", str(binary)], check=True)
            result = subprocess.run([str(binary)], cwd=tmp, capture_output=bool(mutation), text=True)
            if mutation:
                assert result.returncode != 0 and "Assertion" in result.stderr, (name, result.stderr)
            else:
                result.check_returncode()
        for name, harness in (("glyph", GLYPH), ("remap", REMAP), ("display", DISPLAY),
                              ("counter", COUNTER), ("init", INIT), ("constructor", CONSTRUCTOR),
                              ("transitions", TRANSITIONS), ("trigger", TRIGGER)):
            run(name, harness)
        run("strict_timer", DISPLAY, ("80033438", "[5] > 0", "[5] >= 0"))
        run("signed_glyph", GLYPH, ("80030DC0", "character >> 22", "((character >> 22) & 0x1FC)"))
        run("selected_flag", REMAP, ("8003149C", "gManualShift[i] == 1", "gManualShift[i] != 0"))
        run("serial_increment", CONSTRUCTOR, ("8003BDAC", "(gObjSerial++ << 16)", "(++D_80102208 << 16)"))
        print("20480 cases passed; all 4 deliberate mutations rejected")


if __name__ == "__main__":
    main()
