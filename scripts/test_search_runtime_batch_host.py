#!/usr/bin/env python3
"""Synthetic search/runtime checks; callbacks are stubs, not hardware emulation."""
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
#define OFFROAD_HOST_TEST
static unsigned seed=0x25909;
static unsigned random32(void){seed=seed*1664525u+1013904223u;return seed;}
'''

ORDER = r'''
#include "src/c_targets/func_80000874.c"
Racer *D_80105FA8[16];
static void fill(Racer *r){u8 *p=(u8 *)r;for(size_t i=0;i<sizeof *r;i++)p[i]=(u8)random32();}
int main(void){
    static const s32 keys[]={-2147483647-1,-1,0,1,2147483647};
    for(int t=0;t<4096;t++){
        static Racer a,b,ea,eb;Racer *table[16];
        fill(&a);fill(&b);
        unsigned index=t%8;
        a.place=index;b.place=index?index-1:0;
        a.progress=keys[(t/8)%5];b.progress=keys[(t/40)%5];
        a.flags=(t&256)?8:0;b.flags=(t&512)?8:0;
        ea=a;eb=b;
        for(int i=0;i<16;i++)table[i]=D_80105FA8[i]=NULL;
        if(index)table[index-1]=D_80105FA8[index-1]=(t&1024)?NULL:&b;
        table[index]=D_80105FA8[index]=&a;
        if(index && !(t&1024) && b.progress<a.progress && !(a.flags&b.flags&8)){
            ea.place=index-1;eb.place=index;table[index-1]=&a;table[index]=&b;
        }
        func_80000874(&a);
        assert(!memcmp(&a,&ea,sizeof a) && !memcmp(&b,&eb,sizeof b));
        assert(!memcmp(table,D_80105FA8,sizeof table));
    }
    puts("Racer overtake place swap: 4096 cases");
}
'''

POOL = r'''
#include "src/c_targets/func_80004160.c"
#include "src/c_targets/func_800041AC.c"
AnimState D_80102340[200],D_801032CC[1];
AnimState *D_8012C338,*D_80105EAC;
static u32 object[32],entry[8],descriptor[8];
int main(void){
    assert((uintptr_t)object<=UINT32_MAX && (uintptr_t)entry<=UINT32_MAX && (uintptr_t)descriptor<=UINT32_MAX);
    for(int t=0;t<2048;t++){
        u32 before[1000],last[5];
        for(int i=0;i<1000;i++)before[i]=((u32 *)D_80102340)[i]=random32();
        for(int i=0;i<5;i++)last[i]=((u32 *)D_801032CC)[i]=random32();
        D_8012C338=D_80105EAC=(AnimState *)123;func_80004160();
        for(int i=0;i<1000;i++){
            u32 want=before[i];
            if(i%5==0 && i<=990)want=(u32)(uintptr_t)D_801032CC-(198-i/5)*20;
            assert(((u32 *)D_80102340)[i]==want);
        }
        assert(!((u32 *)D_801032CC)[0]);
        for(int i=1;i<5;i++)assert(((u32 *)D_801032CC)[i]==last[i]);
        assert(D_8012C338==D_80102340 && !D_80105EAC);
        u32 eo[32],ee[8],ed[8];
        for(int i=0;i<32;i++)eo[i]=object[i]=random32();
        for(int i=0;i<8;i++){ee[i]=entry[i]=random32();ed[i]=descriptor[i]=random32();}
        ed[1]=descriptor[1]=(descriptor[1]&~0x10000000u)|((t&1)?0x10000000u:0);
        u32 head=random32(),free_head=(t&2)?(u32)(uintptr_t)entry:0;
        D_80105EAC=(AnimState *)(uintptr_t)head;D_8012C338=(AnimState *)(uintptr_t)free_head;
        u32 result=0;
        if(free_head){
            result=free_head;free_head=ee[0];ee[0]=head;head=result;
            ee[1]=(u32)(uintptr_t)object;ee[2]=ed[1];ee[3]=0;ee[4]=(u32)(uintptr_t)descriptor;
            eo[21]=ed[2];
            if(t&1){eo[23]=ed[2]|0x60000000;ee[3]=1;ee[2]=ed[3];eo[21]=ed[4];}
        }
        assert((u32)(uintptr_t)func_800041AC((SceneObject *)object,(s32 *)descriptor)==result && (u32)(uintptr_t)D_8012C338==free_head && (u32)(uintptr_t)D_80105EAC==head);
        assert(!memcmp(object,eo,sizeof eo) && !memcmp(entry,ee,sizeof ee) && !memcmp(descriptor,ed,sizeof ed));
    }
    puts("Free-list initialization/allocation: 4096 cases");
}
'''

SEARCH = r'''
#include "src/c_targets/func_800404C4.c"
#include "src/c_targets/func_80040554.c"
u32 D_8009714C;
s32 D_8012C4FC,*D_800963BC;
static u32 object[16],offsets[16];static int calls,hit,phase;
typedef struct {u32 address,argument;float mode;} Event;
static Event trace[32];
static s32 external(u32 a,u32 b,float mode){
    assert(calls<32);trace[calls]=(Event){a,b,mode};
    object[11]+=17;object[8]^=0x19283746;D_8009714C=4+(calls%3)*4;
    if(mode==0.0f)object[10]=2;
    return calls++==hit?1:phase;
}
s32 func_80040648(CollFace *a,float *b,float mode){return external((u32)(uintptr_t)a,(u32)(uintptr_t)b,mode);}
static int reference(int variant,int count){
    u32 base=object[11],offset=0;
    if(variant)for(int i=0;i<count;i++){
        if((s32)offsets[i]<0)continue;
        if(external(object[11]+offsets[i],object[8],0)==1){D_8012C4FC=offsets[i];return 1;}
    }
    int total=(s32)object[10]>=0?(int)object[10]+1:1;
    for(int i=0;i<total;i++){
        if(external(base+offset,object[8],variant?1:-1)==1){D_8012C4FC=offset;return 1;}
        offset+=D_8009714C;
    }
    return 0;
}
int main(void){
    D_800963BC=(s32 *)offsets;
    for(int t=0;t<4096;t++)for(int variant=0;variant<2;variant++){
        u32 initial[16],expected[16];Event events[32];
        for(int i=0;i<16;i++){initial[i]=object[i]=random32();offsets[i]=(t&(1<<(i%12)))?0xFFFFFFFFu:4u*i;}
        initial[10]=object[10]=(t&32)?(u32)-1:(u32)(t%6);
        int count=t%10-2;hit=(t/10)%15;phase=(t%3==0)?0:(t%3==1)?-1:2;
        u32 oldwinner=random32(),oldstride=random32();D_8012C4FC=oldwinner;D_8009714C=oldstride;calls=0;
        int want=reference(variant,count),n=calls;u32 winner=D_8012C4FC,stride=D_8009714C;
        memcpy(expected,object,sizeof object);memcpy(events,trace,sizeof trace);
        memcpy(object,initial,sizeof object);D_8012C4FC=oldwinner;D_8009714C=oldstride;calls=0;
        int actual=variant?func_80040554((SceneModel *)object,count):func_800404C4((SceneModel *)object);
        assert(actual==want && calls==n && winner==(u32)D_8012C4FC && stride==D_8009714C);
        assert(!memcmp(object,expected,sizeof object));
        for(int i=0;i<n;i++)assert(trace[i].address==events[i].address && trace[i].argument==events[i].argument && trace[i].mode==events[i].mode);
    }
    puts("Two-stage and direct candidate searches: 8192 cases");
}
'''

DISPATCH = r'''
#include "src/c_targets/func_80028460.c"
ObjBehaviorEntry *D_80094B54;u32 D_8007F96C;
static u32 *wanted;static u32 expected_key,expected_index;static int calls;static s32 answer;
static s32 callback(SceneObject *object,u32 index,u32 key){assert((u32 *)object==wanted && index==expected_index && key==expected_key);calls++;((u32 *)object)[2]^=0x123;return answer;}
s32 (*D_8006D1E0[8])(SceneObject *,u32,u32)={callback,callback,callback,callback,callback,callback,callback,callback};
int main(void){
    for(int t=0;t<4096;t++){
        u32 object[32],expected[32],table[18];
        for(int i=0;i<32;i++)expected[i]=object[i]=random32();
        u16 key=(t&128)?65535:(u16)(random32()>>16);((u16 *)expected)[12]=((u16 *)object)[12]=key;
        int length=t%9,match=(t/9)%9;expected_index=(t/81)%8;expected_key=key;
        for(int i=0;i<length;i++){table[i*2]=((u32)key+1)&65535;if(table[i*2]==65535)table[i*2]=65534;table[i*2+1]=i%8;}
        if(match<length){table[match*2]=key;table[match*2+1]=expected_index;}
        table[length*2]=65535;D_80094B54=(ObjBehaviorEntry *)table;D_8007F96C=random32();wanted=object;calls=0;answer=(s32)random32();
        int found=match<length && key!=65535;
        if(found)expected[2]^=0x123;else expected[5]&=D_8007F96C;
        assert(func_80028460((SceneObject *)object)==(found?answer:0) && calls==found && !memcmp(object,expected,sizeof object));
    }
    puts("Sentinel callback lookup/direct failure mask: 4096 cases");
}
'''

COMPANION = r'''
#include "src/c_targets/func_8002F42C.c"
SoundSlot *D_80081830;s32 D_800D5924;GameTask *D_80106000;
static u32 contexts[2][32];static int calls,adjust,change;static u32 callback;static s32 delay,value;
void func_80043EBC(u32 a,s32 b){assert(a==callback && b==delay);calls++;}
void func_80046EE0(s32 handle,s32 v){assert(!handle && v==value && !calls);adjust++;if(change)D_80106000=(GameTask *)contexts[1];}
int main(void){
    static const s32 limits[]={-2147483647-1,-32769,-32768,-1,0,1,32767,32768,2147483647};
    for(int t=0;t<4096;t++){
        SoundSlot table[1]={{(s16)(random32()>>16),0,0,0,0,{0,0},0.0f}};D_80081830=table;D_800D5924=limits[t%9];
        for(int k=0;k<2;k++)for(int i=0;i<32;i++)contexts[k][i]=random32();
        D_80106000=(GameTask *)contexts[0];change=!!(t&1);calls=adjust=0;
        int want=table[0].volume<D_800D5924;
        value=table[0].volume+4;if(value>D_800D5924)value=D_800D5924;
        callback=contexts[want&&change][1];delay=want?1:-1;func_8002F42C();
        assert(calls==1 && adjust==want && D_80106000==(GameTask *)contexts[want&&change]);
    }
    puts("Companion ramp/live-context callback: 4096 cases");
}
'''

DETACH = r'''
#include "src/c_targets/func_8002F4A4.c"
#include "src/c_targets/func_8002F508.c"
GameTask *D_80106000;u32 D_8007F96C;
static u32 contexts[2][32],object[32];static int calls,cleanup,change;static u32 callback;static s32 delay;
void func_80043EBC(u32 a,s32 b){assert(a==callback && b==delay);calls++;}
void func_8004C658(SceneObject *o){u32 *p=(u32 *)o;assert(p==object && !p[22] && !(p[5]&D_8007F96C) && !calls);cleanup++;if(change)D_80106000=(GameTask *)contexts[1];}
int main(void){
    for(int t=0;t<4096;t++){
        for(int k=0;k<2;k++)for(int i=0;i<32;i++)contexts[k][i]=random32();
        change=!!(t&1);
        for(int variant=0;variant<2;variant++){
            u32 expected[32];for(int i=0;i<32;i++)expected[i]=object[i]=random32();
            contexts[0][5]=(u32)(uintptr_t)object;D_80106000=(GameTask *)contexts[0];D_8007F96C=random32();
            expected[5]&=~D_8007F96C;expected[22]=0;calls=cleanup=0;
            callback=contexts[variant==0 && change][1];delay=-1;
            if(variant)func_8002F508();else func_8002F4A4();
            assert(calls==1 && cleanup==!variant && !memcmp(expected,object,sizeof object));
        }
    }
    puts("Companion detach/live-context callbacks: 8192 cases");
}
'''

LOOKUP = r'''
#include "src/c_targets/func_80037E3C.c"
#include "src/c_targets/func_800469E0.c"
RaceTruckChance D_8006E2A0[1][4][3];static u32 chance_words[24];s32 D_800D5310[8];s32 D_8006DA10;Racer D_80103BF0[8];
int main(void){
    for(int t=0;t<4096;t++){
        u32 key=random32(),flags=random32(),want=flags;
        for(int i=0;i<24;i++)chance_words[i]=random32()>>24;
        chance_words[t%12*2]=key&255;
        for(int g=0;g<4;g++)for(int i=0;i<3;i++)if(chance_words[g*6+i*2]==(key&255))want|=1u<<g;
        memcpy(D_8006E2A0,chance_words,sizeof chance_words);
        func_80037E3C(&flags,key);assert(flags==want);
        for(int i=0;i<8;i++)D_800D5310[i]=(random32()>>16)%8;
        D_8006DA10=t%10-2;u32 p=(u32)(uintptr_t)&D_80103BF0[t%9];int found=-1;
        for(int i=0;i<D_8006DA10;i++)if(p==(u32)(uintptr_t)&D_80103BF0[D_800D5310[i]]){found=i;break;}
        assert(func_800469E0((Racer *)(uintptr_t)p)==found);
    }
    puts("Flag groups and player-object lookup: 8192 cases");
}
'''

WRAPPERS = r'''
#include "src/c_targets/func_8004719C.c"
#include "src/c_targets/func_800471E8.c"
#include "src/c_targets/func_80047210.c"
volatile u32 D_801021FC[2];s32 D_8012C2D0;static int sequence;
void func_8004714C(void){sequence=sequence*10+1;}
void func_80047104(void){sequence=sequence*10+2;}
void func_80047238(void){sequence=sequence*10+3;}
int main(void){
    for(int t=0;t<2048;t++){
        D_801021FC[0]=random32();D_8012C2D0=t%40-10;sequence=0;
        int want=(D_801021FC[0]&256) && D_8012C2D0>=15;func_8004719C();assert(sequence==want);
        sequence=0;func_800471E8();assert(sequence==13);
        sequence=0;func_80047210();assert(sequence==23);
    }
    puts("Threshold and ordered wrappers: 6144 cases");
}
'''

BUFFER = r'''
#include "src/c_targets/func_8004F538.c"
volatile s32 D_801001E8;u32 D_800971D0,D_80096374,D_8009599C;Gfx *D_80103894;
GfxListSlot D_80105EB0[2]; /* five words each: start, unk04, length, free, parity */
#define SLOT_WORD(i,j) (((u32 *)D_80105EB0)[(i)*5+(j)])
int main(void){
    for(int t=0;t<4096;t++){
        u32 slots[2][5];for(int i=0;i<2;i++)for(int j=0;j<5;j++)SLOT_WORD(i,j)=random32();
        SLOT_WORD(0,3)=t&1;SLOT_WORD(1,3)=t&2;memcpy(slots,D_80105EB0,sizeof slots);
        D_801001E8=t%4-2;int index=D_801001E8;
        u32 count=D_80096374=random32(),buffer=random32();D_80103894=(Gfx *)(uintptr_t)buffer;D_800971D0=random32();D_8009599C=random32();
        if(index<0)for(int i=0;i<2;i++)if(slots[i][3]){index=i;slots[i][3]=0;break;}
        int result=-1;
        if(index>=0){result=0;count=D_800971D0;buffer=slots[index][0];slots[index][4]=D_8009599C;}
        assert(func_8004F538()==result && D_801001E8==index && D_80096374==count && (u32)(uintptr_t)D_80103894==buffer);
        assert(!memcmp(slots,D_80105EB0,sizeof slots));
    }
    puts("Two-buffer acquisition/pending flags: 4096 cases");
}
'''

TIMED = r'''
#include <stddef.h>
#include "src/c_targets/func_80019FBC.c"
s32 D_80094968;static Racer object,expected;static int calls,sound,compute;static float returned;
void func_80048410(s32 id){assert(id==111 && !calls);sound++;object.flags^=0x01000000;}
float func_8001A0E0(Racer *p,float value){assert(p==&object && value==39.11111068725586f && !calls);compute++;assert(!memcmp(&object,&expected,offsetof(Racer,driveRatio)));return returned;}
void func_80046A50(Racer *p,s32 timer){assert(p==&object && timer==expected.nitroTimer);calls++;assert(!memcmp(&object,&expected,sizeof object));object.truck^=17;}
int main(void){
    for(int t=0;t<4096;t++){
        for(size_t i=0;i<sizeof object;i++)((u8 *)&expected)[i]=((u8 *)&object)[i]=random32();
        expected.flags=object.flags=(object.flags&~0x1000002u)|((t&1)?2:0)|((t&2)?0x1000000:0);
        expected.nitroTimer=object.nitroTimer=(t&4)?random32():0;expected.nitroCount=object.nitroCount=t%4?random32():0;
        expected.boost=object.boost=expected.driveRatio=object.driveRatio=expected.torqueScale=object.torqueScale=expected.gripScale=object.gripScale=(float)(t%500-250)*0.125f;
        returned=(float)(t-2048)*0.03125f;int want_sound=!!(object.flags&2),want_compute=!object.nitroTimer;
        if(want_sound)expected.flags^=0x1000000;
        expected.flags=(expected.flags|0x1000)&~0x10000000u;expected.nitroCount=(u32)expected.nitroCount-1;
        expected.nitroTimer=(u32)expected.nitroTimer+((expected.flags&0x1000000)?360:180);
        if(want_compute){expected.torqueScale+=0.67f;expected.boost+=0.3f;expected.gripScale-=0.15f;expected.driveRatio=returned;}
        calls=sound=compute=0;D_80094968=123;func_80019FBC(&object);
        expected.truck^=17;assert(calls==1 && sound==want_sound && compute==want_compute && D_80094968==15 && !memcmp(&object,&expected,sizeof object));
    }
    puts("Timed model-state update/live callback state: 4096 cases");
}
'''

FLOAT_HELPER = r'''
#include "src/c_targets/func_8001A0E0.c"
RacerParams *D_80095994;RacerBody *D_8015E630;static Racer object;static RacerBody owner;static u32 physics[40];
static float argument,answer,replacement;static int calls;
float func_80042A30(float value){assert(value==argument && D_80095994==(RacerParams *)physics && D_8015E630==&owner);calls++;object.driveRatio=replacement;return answer;}
int main(void){
    for(int t=0;t<4096;t++){
        object.body=&owner;object.params=(RacerParams *)physics;
        float a=(float)((int)(random32()>>16)%200-100)*0.0625f;
        float b=(float)((int)(random32()>>16)%200-100)*0.125f;
        float c=(float)((int)(random32()>>16)%200-100)*0.25f;
        float input=(float)(t%100-50)*0.0625f;
        owner.rearY=a;((float *)physics)[35]=b;object.driveRatio=c;
        float base=a*13.962634086608887f;argument=((input*b)*c)+base;
        answer=(float)(t%31-15)*0.125f;replacement=c+0.75f;
        float want=(replacement*base)*answer;calls=0;
        float actual=func_8001A0E0(&object,input);
        assert(calls==1 && !memcmp(&actual,&want,sizeof want));
    }
    puts("Floating model-state helper/finite inputs and post-call reread: 4096 cases");
}
'''


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--draft", action="store_true")
    args = parser.parse_args()
    directory = "src/nonmatching/state" if args.draft else "src/c_targets"
    with tempfile.TemporaryDirectory(prefix="search-runtime-") as tmp:
        def run(name, harness, mutation=None):
            harness = harness.replace("src/c_targets", directory)
            if mutation and not args.draft:
                harness = mutate(harness, f"func_{mutation[0]}", *mutation[1:])
            elif mutation:
                function, old, new = mutation
                relative = f"{directory}/func_{function}.c"
                original = (ROOT / relative).read_text()
                assert original.count(old) == 1, (function, old)
                altered = Path(tmp) / (name + "_mutant.c")
                altered.write_text(resolve_includes(original.replace(old, new)))
                harness = harness.replace(f'"{relative}"', f'"{altered}"')
            source, binary = Path(tmp) / (name + ".c"), Path(tmp) / name
            source.write_text(resolve_includes(PRELUDE + harness))
            # func_80028460 takes the shared SceneObject, laid over u32 words
            # as on the target, so its harness is built with -m32; so do the
            # anim pool (AnimState), the detach tasks (SceneTask) and the
            # face searches (SceneModel).
            subprocess.run(["cc", *(["-m32"] if name in ("dispatch", "failure_mask", "pool", "pool_flag", "detach", "search", "search_count", "search_base") else []),
                            "-std=gnu99", "-O2", "-Wall", "-Wextra", "-Werror", "-no-pie",
                            "-fno-strict-aliasing", "-ffp-contract=off", "-fsanitize=undefined",
                            # Sources keep 32-bit pointer words as on the target; the
                            # harness objects are static and -no-pie keeps them below 4 GB.
                            "-Wno-int-to-pointer-cast", "-Wno-pointer-to-int-cast",
                            "-fno-sanitize-recover=all", "-I", str(ROOT), "-I", str(ROOT / "include"),
                            "-I", str(ROOT / "sdk/os20i/extracted-20260903-1/usr/include"),  # PR/mbi.h for offroad_gfx.h
                            str(source), "-o", str(binary)], check=True)
            result = subprocess.run([str(binary)], cwd=tmp, capture_output=bool(mutation), text=True)
            if mutation:
                assert result.returncode != 0 and "Assertion" in result.stderr, (name, result.stderr)
            else:
                result.check_returncode()
        for name, harness in (("order", ORDER), ("pool", POOL), ("search", SEARCH), ("dispatch", DISPATCH),
                              ("companion", COMPANION), ("detach", DETACH), ("lookup", LOOKUP), ("wrappers", WRAPPERS),
                              ("buffer", BUFFER), ("timed", TIMED), ("float_helper", FLOAT_HELPER)):
            run(name, harness)
        run("search_count", SEARCH, ("800404C4", "--remaining >= 0", "--remaining > 0"))
        run("search_base", SEARCH, ("80040554", "base + offset", "((void)base,(u8 *)model->faces+offset)"))
        run("failure_mask", DISPATCH, ("80028460", "object->flags&=gObjFlagHasTask", "object->flags&=~gObjFlagHasTask"))
        run("ramp_step", COMPANION, ("8002F42C", "current + 4", "current + 3"))
        run("pool_flag", POOL, ("800041AC", "entry->timer&0x10000000", "entry->timer&0x20000000"))
        run("threshold", WRAPPERS, ("8004719C", ">= 15", "> 15"))
        run("pending", BUFFER, ("8004F538", "gGfxLists[index].free=0;", "gGfxLists[index].free=1;"))
        run("duration", TIMED, ("80019FBC", "else racer->nitroTimer = 180;", "else racer->nitroTimer = 181;"))
        run("float_order", FLOAT_HELPER, ("8001A0E0", "racer->driveRatio*base*result", "racer->driveRatio*result*base"))
        print("59392 cases passed; all 9 deliberate mutations rejected")


if __name__ == "__main__":
    main()
