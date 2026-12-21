#!/usr/bin/env python3
"""Synthetic checks for companion/component C; external calls are test doubles."""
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
static unsigned seed=0x24909;
static unsigned random32(void){seed=seed*1664525u+1013904223u;return seed;}
'''
COMPANIONS = r'''
#include "src/c_targets/func_8002851C.c"
#include "src/c_targets/func_80028648.c"
#include "src/c_targets/func_80028774.c"
#include "src/c_targets/func_800287E0.c"
u32 D_8007F96C,D_8006D2B4[8];SoundZone *D_8006D388[8];SoundZoneCtx *D_800D425C;
static u32 object[32],tasks[3][32],child[32],before_flags,oldmask,newmask,packed,slot;
static int variant,present,fail_init,fail_child,redirect,queried,created,allocated;
void func_8002EBBC(void){}
OffroadSchedulerItem *func_8002886C(SoundZone *id){
    assert(variant<2 && queried++==0 && id==D_8006D388[slot]);
    assert(object[5]==(before_flags&~oldmask));return present?(OffroadSchedulerItem *)object:0;
}
static u32 *allocate(u32 code,u32 flags,int family){
    assert(flags==packed);
    if(code==(u32)(uintptr_t)func_8002EBBC){
        assert(variant<2 && family==1 && queried==1 && !present && created++==0);
        return fail_init?0:tasks[0];
    }
    assert(code==55 && allocated++==0 && family==(variant&1));
    if(variant<2)assert((u32 *)D_800D425C==(present?0:tasks[0]));
    D_8007F96C=newmask;D_8006D388[slot]=(SoundZone *)((uintptr_t)D_8006D388[slot]^0xAABBCCDD);
    if(redirect)D_800D425C=(SoundZoneCtx *)tasks[1];
    return fail_child?0:child;
}
void *func_80043E28(OffroadSchedulerCallback code,u32 flags){return allocate((u32)(uintptr_t)code,flags,1);}
void *func_80043CF0(OffroadSchedulerCallback code,u32 flags){return allocate((u32)(uintptr_t)code,flags,0);}
int main(void){
    for(int t=0;t<2048;t++)for(variant=0;variant<4;variant++){
        u32 eo[32],et[3][32],ec[32],*want,*got,*global;
        for(int i=0;i<32;i++){
            eo[i]=object[i]=random32();ec[i]=child[i]=random32();
            for(int j=0;j<3;j++)et[j][i]=tasks[j][i]=random32();
        }
        before_flags=object[5];oldmask=D_8007F96C=random32();newmask=random32();
        slot=t%8;u32 group=random32();packed=(group<<16)|0xA00;
        present=t&1;fail_init=(t>>1)&1;fail_child=(t>>2)&1;redirect=(t>>4)&1;
        D_8006D388[slot]=(SoundZone *)(uintptr_t)random32();D_8006D2B4[slot]=(variant<2 && (t&8))?0:55;
        D_800D425C=(SoundZoneCtx *)tasks[2];queried=created=allocated=0;
        switch(variant){
        case 0:got=(u32 *)func_8002851C((SceneObject *)object,slot,group);break;
        case 1:got=(u32 *)func_80028648((SceneObject *)object,slot,group);break;
        case 2:got=(u32 *)func_80028774((SceneObject *)object,slot,group);break;
        default:got=(u32 *)func_800287E0((SceneObject *)object,slot,group);break;
        }
        global=tasks[2];want=0;
        if(variant<2){
            eo[5]&=~oldmask;assert(queried==1 && created==!present);
            if(present || !fail_init){
                global=present?0:tasks[0];
                if(D_8006D2B4[slot]){
                    assert(allocated==1);if(redirect)global=tasks[1];
                    if(!fail_child){
                        ec[5]=(u32)(uintptr_t)object;ec[24]=2;
                        eo[22]=(u32)(uintptr_t)child;eo[5]|=newmask;
                    }
                }else assert(allocated==0);
                if(!D_8006D2B4[slot] || !fail_child){
                    want=global;
                    if(global){int j=global==tasks[0]?0:1;
                        et[j][6]=D_8006D2B4[slot]?child[3]:0;
                        et[j][5]=(u32)(uintptr_t)object;et[j][24]=1;et[j][7]=(u32)(uintptr_t)D_8006D388[slot];
                    }
                }
            }else assert(allocated==0);
        }else{
            assert(!queried && !created && allocated==1);
            if(redirect)global=tasks[1];
            if(fail_child)eo[5]&=~newmask;
            else{want=child;ec[5]=(u32)(uintptr_t)object;eo[22]=(u32)(uintptr_t)child;}
        }
        assert(got==want && (u32 *)D_800D425C==global);
        assert(!memcmp(eo,object,sizeof eo) && !memcmp(et,tasks,sizeof et) && !memcmp(ec,child,sizeof ec));
    }
    puts("Companion creation/attachment: 8192 cases");
}
'''
CLEANUP = r'''
#include "src/c_targets/func_80028D94.c"
u32 D_8007F95C,D_8007F96C;
static u32 context[12],object[32],owner[8],mask;
static int yields,queries,limit,has_owner,stopped,sounded;
void func_80043FBC(s32 a,s32 b){
    assert(a==0 && b==1 && ++yields<=limit);
    if(yields>=2)object[5]|=D_8007F95C;
}
s32 func_80006C10(s32 a){
    assert((u32)a==object[8]);queries++;context[6]=(yields&1)?0x80000000:17;
    return yields==limit?(s32)context[6]:(s32)context[6]+1;
}
AnimState *func_80004248(SceneObject *p){assert((u32 *)p==object && yields==limit);D_8007F96C=mask;return has_owner?(AnimState *)owner:0;}
s32 func_800475D4(u32 a,u8 b,float c){
    /* On the target the 1.0f travels in a2 as 0x3F800000 (o32, int first argument). */
    assert((u32)a==context[7] && b==(context[8]&255) && c==1.0f && !stopped);sounded++;
    return 0;
}
void func_80043FF0(void){assert(object[22]==0 && stopped++==0);}
int main(void){
    for(int t=0;t<2048;t++){
        u32 eo[32],ep[8];
        for(int i=0;i<32;i++)object[i]=random32();
        for(int i=0;i<8;i++)ep[i]=owner[i]=random32();
        D_8007F95C=1u<<(t%32);object[5]&=~D_8007F95C;
        memcpy(eo,object,sizeof eo);eo[5]|=D_8007F95C;
        mask=random32();D_8007F96C=~mask;eo[5]&=~mask;eo[22]=0;
        has_owner=t&1;if(has_owner)ep[2]&=0x7FFFFFFF;
        context[7]=(t&2)?random32()|1:0;context[8]=random32();
        yields=queries=stopped=sounded=0;limit=2+t%7;
        func_80028D94((ObjApproachCtx *)context,(SceneObject *)object);
        assert(yields==limit && queries==limit-1 && stopped==1 && sounded==!!context[7]);
        assert(!memcmp(eo,object,sizeof eo) && !memcmp(ep,owner,sizeof ep));
    }
    puts("Companion cleanup/live callback fields: 2048 cases");
}
'''
WRAPPERS = r'''
#include "src/c_targets/func_80028E64.c"
#include "src/c_targets/func_80028EA0.c"
#include "src/c_targets/func_80028EE0.c"
GameTask *D_80106000;static u32 context[12],object[32],expected[12];static int calls;
void func_80028D94(ObjApproachCtx *a,SceneObject *b){assert((u32 *)a==context && (u32 *)b==object && !memcmp(expected,context,sizeof expected));calls++;}
int main(void){
    D_80106000=(GameTask *)context;
    for(int t=0;t<2048;t++)for(int v=0;v<3;v++){
        for(int i=0;i<12;i++)expected[i]=context[i]=random32();
        expected[5]=context[5]=(u32)(uintptr_t)object;
        expected[6]=v==2?6400:12800;expected[7]=v==0?255:v==1?93:0;
        if(v!=2)expected[8]=255;
        calls=0;if(v==0)func_80028E64();else if(v==1)func_80028EA0();else func_80028EE0();
        assert(calls==1 && !memcmp(expected,context,sizeof expected));
    }
    puts("Cleanup parameter wrappers: 6144 cases");
}
'''
WAITER = r'''
#include "src/c_targets/func_8004CE80.c"
s32 D_8010227C[8],D_801067C4[8];u32 D_8007F974;RacerBody *D_80105F18[8];
static u32 object[32];static int slot,limit,first,yields,stopped;
void func_80043FBC(s32 a,s32 b){
    assert(a==0 && b==1 && ++yields<=limit);
    if(yields==limit){D_8010227C[slot]=first;D_801067C4[slot]=0;}
}
void func_80043FF0(void){stopped++;}
int main(void){
    for(int t=0;t<2048;t++){
        u32 expected[32];for(int i=0;i<32;i++)expected[i]=object[i]=random32();
        slot=t%8;limit=1+t%11;first=(t>>3)&1;yields=stopped=0;D_8007F974=random32();
        D_80105F18[slot]=(RacerBody *)object;D_8010227C[slot]=0;D_801067C4[slot]=1;
        if(!first)expected[5]|=D_8007F974;
        func_8004CE80(slot);assert(yields==limit && stopped==1 && !memcmp(expected,object,sizeof expected));
    }
    puts("Two-condition slot waiter: 2048 cases");
}
'''
CONTEXT = r'''
#include "src/c_targets/func_8004CF20.c"
#include "src/c_targets/func_8004CF78.c"
GameTask *D_80106000;s32 D_800D52D8[8];u8 D_80094960;
static u32 context[8];static int calls;
void func_8004CFA4(u32 a,u32 b){assert(a==1 && b==context[5]);calls++;}
int main(void){
    D_80106000=(GameTask *)context;
    for(int t=0;t<2048;t++)for(int v=0;v<2;v++){
        u32 expected[8];for(int i=0;i<8;i++)expected[i]=D_800D52D8[i]=random32();
        context[5]=t%8;D_80094960=t%256;u8 flags=D_80094960;
        calls=0;if(v){func_8004CF78();}else{expected[context[5]]=1;flags=(flags&0xF1)|4;func_8004CF20();}
        assert(calls==1 && D_80094960==flags && !memcmp(expected,D_800D52D8,sizeof expected));
    }
    puts("Context mode/dispatch: 4096 cases");
}
'''
COMPONENT = r'''
#include "src/c_targets/func_8003BAE8.c"
s32 D_80096A34;u16 D_80102208;u32 *D_8006E9E8[16];u32 D_8006EAC8[16];
u32 D_801EC758[8],D_801EC7AC[8];
static u32 model[300],owner[32],object[32],variants[4],slot,flags;
static int checks,allocated,initialized,fail_first,fail_second,fail_alloc,mutate;
ParticleSprite *func_8003BD1C(Racer *a,RacerBody *b,s32 c,u32 *d){
    assert((u32 *)a==model && (u32 *)b==owner && (u32)c==slot && d==(checks?D_801EC7AC:D_801EC758));
    checks++;if(mutate){model[4]=0;D_80096A34=0;}
    return (ParticleSprite *)(uintptr_t)(checks==1?!fail_first:!fail_second);
}
void *func_80044510(u32 *tmpl){
    u32 id=(u32)(uintptr_t)tmpl;assert(allocated++==0 && id==variants[D_80102208&3]);
    model[70+slot*26+18]=11;D_8006EAC8[11]=flags;
    return fail_alloc?0:(ParticleSprite *)object;
}
Particle *func_8003BE78(ParticleSprite *a,Racer *b,RacerBody *c,s32 d,u32 e){
    assert((u32 *)a==object && (u32 *)b==model && (u32 *)c==owner && d==(s32)slot && e==flags);initialized++;return 0;
}
int main(void){
    for(int t=0;t<4096;t++){
        slot=t%4;u32 *part=model+70+slot*26;
        memset(model,0,sizeof model);model[4]=(u32)(uintptr_t)owner;
        int eligible=(t>>2)%4;part[0]=(u32)eligible<<30;model[0]=(t&16)?2:0;part[18]=(t&32)?9:7;
        int special=!!model[0] && part[18]==9;
        fail_first=!!(t&64);fail_second=!!(t&128);fail_alloc=!!(t&256);mutate=!!(t&512);
        static const u32 counts[]={0,89,90,91,0xFFFFFFFF,0x80000000};
        D_80096A34=counts[(t/7)%6];u32 count=D_80096A34;
        D_80102208=(u16)random32();flags=random32();
        for(int i=0;i<4;i++)variants[i]=random32();
        int available=!(t&1024);D_8006E9E8[7]=D_8006E9E8[9]=available?variants:0;
        checks=allocated=initialized=0;
        int nchecks=eligible&&special?(fail_first?1:2):0;
        int accepted=eligible && (!special || (!fail_first && !fail_second));
        if(nchecks && mutate)count=0;
        int allocation=accepted && (s32)count<90 && available;
        u32 *got=func_8003BAE8((Racer *)model,slot);
        assert(checks==nchecks && allocated==allocation && initialized==(allocation&&!fail_alloc));
        assert(got==(allocation&&!fail_alloc?variants:0));
    }
    puts("Component variants/capacity/failure and callback rereads: 4096 cases");
}
'''
EVENT = r'''
#include "src/c_targets/func_80007760.c"
s32 D_8012C594,D_80101B04,D_8012C120;u32 D_800963B8,D_8006D9DC;
u32 *D_8006CECC[4],*D_8006CEA8[4];s32 D_8006CEF0[4],D_8006CF14[4];
static u32 sequences[4][8],awards[4][8],bonus,newtotal,newcategory,newtier;static int calls,change;
s32 func_80048388(s32 a){
    assert(a==32 && calls++==0);
    if(change){D_8012C594=newcategory;D_8012C120=newtier;D_800963B8=newtotal;}
    return bonus;
}
int main(void){
    for(int t=0;t<4096;t++){
        u32 object[1]={random32()},before,progress,tier,total,category,flags;
        for(int j=0;j<4;j++){
            D_8006CECC[j]=sequences[j];D_8006CEA8[j]=awards[j];
            for(int i=0;i<8;i++){sequences[j][i]=random32();awards[j][i]=random32();}
            D_8006CEF0[j]=(t+j)%10-1;D_8006CF14[j]=(t+j*3)%10-1;
        }
        object[0]=(object[0]&~9u)|(t&1)|(t&8);
        before=object[0];category=D_8012C594=t%4;progress=D_80101B04=(t/4)%8;tier=D_8012C120=(t/32)%8;
        total=D_800963B8=random32();flags=D_8006D9DC=random32();
        u32 event=sequences[category][progress];if(t&2)event^=1;
        int eligible=(before&9)==1 && event==sequences[category][progress];
        bonus=random32();calls=0;change=!!(t&4);newcategory=(category+1)%4;newtier=(tier+1)%8;newtotal=random32();
        if(eligible){
            progress++;if((s32)progress>=D_8006CEF0[category])progress=0;
            u32 current=category;if(change){current=newcategory;tier=newtier;total=newtotal;}
            total+=awards[category][tier]+bonus;
            if((s32)tier<(s32)((u32)D_8006CF14[current]-1))tier++;
            flags|=2;
        }
        func_80007760((Racer *)object,event);
        assert(calls==eligible && object[0]==before && (u32)D_80101B04==progress);
        assert((u32)D_8012C120==tier && (u32)D_800963B8==total && D_8006D9DC==flags);
        assert((u32)D_8012C594==(eligible&&change?newcategory:category));
    }
    puts("Event sequence/award and live callback state: 4096 cases");
}
'''


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--draft", action="store_true")
    args = parser.parse_args()
    directory = "src/nonmatching/state" if args.draft else "src/c_targets"
    with tempfile.TemporaryDirectory(prefix="companion-component-") as tmp:
        def run(name, harness, mutation=None):
            harness = harness.replace("src/c_targets", directory)
            if mutation and not args.draft:
                harness = mutate(harness, f"func_{mutation[0]}", *mutation[1:])
            elif mutation:
                function, old, new = mutation
                relative = f"{directory}/func_{function}.c"
                source = (ROOT / relative).read_text()
                assert source.count(old) == 1, (function, old)
                altered = Path(tmp) / (name + "_mutant.c")
                altered.write_text(resolve_includes(source.replace(old, new)))
                harness = harness.replace(f'"{relative}"', f'"{altered}"')
            source, binary = Path(tmp) / (name + ".c"), Path(tmp) / name
            source.write_text(resolve_includes(PRELUDE + harness))
            # -m32 gives the shared records (SceneObject, SceneTask) their
            # retail 4-byte pointer fields, so the harness word arrays line up;
            # -no-pie keeps the static harness objects at fixed addresses.
            subprocess.run(["cc", "-m32", "-std=gnu99", "-O2", "-Wall", "-Wextra", "-Werror", "-no-pie",
                            "-Wno-int-to-pointer-cast", "-Wno-pointer-to-int-cast",
                            "-fno-strict-aliasing", "-ffp-contract=off", "-fsanitize=undefined",
                            "-fno-sanitize-recover=all", "-I", str(ROOT), "-I", str(ROOT / "include"),
                            str(source), "-o", str(binary)], check=True)
            result = subprocess.run([str(binary)], cwd=tmp, capture_output=bool(mutation), text=True)
            if mutation:
                assert result.returncode != 0 and "Assertion" in result.stderr, (name, result.stderr)
            else:
                result.check_returncode()
        for name, harness in (("companions", COMPANIONS), ("cleanup", CLEANUP),
                              ("wrappers", WRAPPERS), ("waiter", WAITER), ("context", CONTEXT),
                              ("component", COMPONENT), ("event", EVENT)):
            run(name, harness)
        run("child_kind", COMPANIONS, ("8002851C", "child->startKind = 2", "child->startKind = 3"))
        run("slot_priority", WAITER, ("8004CE80", "if (gCameraMode[index])", "if (!D_8010227C[index])"))
        run("capacity", COMPONENT, ("8003BAE8", ">= 90", "> 90"))
        run("serial_variant", COMPONENT, ("8003BAE8", "gObjSerial & 3", "D_80102208 & 1"))
        run("event_mask", EVENT, ("80007760", "racer->flags & 9", "racer->flags & 1"))
        print("30720 cases passed; all 5 deliberate mutations rejected")


if __name__ == "__main__":
    main()
