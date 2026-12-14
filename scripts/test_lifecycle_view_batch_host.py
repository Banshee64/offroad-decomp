#!/usr/bin/env python3
"""Synthetic lifecycle/view checks; external calls are stubs, not hardware execution."""
import argparse
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
PRELUDE = r'''
#include <assert.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#define OFFROAD_HOST_TEST
static unsigned seed=0x24509;
static unsigned random32(void){seed=seed*1664525u+1013904223u;return seed;}
'''
INITIALIZER = r'''
#include "src/c_targets/func_80037EA0.c"
u32 D_801067B4,D_800904BC,D_800928E0,D_800907E4,D_80105D84,D_80096A78;
u32 D_801BE768[4],D_800CF618[4],D_801ACC30[4],D_80095F90[4],D_801E4060[4],D_801067A8[4];
u32 D_80096350[6],D_80105FD0[4],D_8015E674[4],D_80095F80[4],D_8009717C[4];
u32 D_800970E8,D_8012C254,D_80096A98,D_80090434,D_8009628C;
u32 D_800D5324,D_800903D8,D_80103A60,D_80103898,D_8015E634,D_80103BE8;
u32 D_80097130,D_800963AC,D_8006E770,D_8006E774,D_80092938;
u16 D_80102208;
static int calls,optional;static u32 returns[3],outputs[3];
u32 func_80040DE8(u32 *a,u32 *b){
    int i=calls==3?2:calls;
    assert(i<3 && a==(i==0?D_801BE768:i==1?D_801ACC30:D_801E4060));
    assert(b==(i==0?D_800CF618:i==1?D_80095F90:D_801067A8));
    assert(!D_801067B4 && !D_800904BC);
    if(i)assert(D_800928E0==returns[0]);
    if(i==2)assert(D_800907E4==returns[1] && optional);
    *b=outputs[i];calls++;return returns[i];
}
void func_80038040(void){assert(calls++==2 && D_800907E4==returns[1]);D_80105D84=optional;}
int main(void){
    u32 *zeros[]={&D_801067B4,&D_800904BC,&D_8012C254,&D_80096A98,&D_8009628C,
        &D_800D5324,&D_800903D8,&D_80103A60,&D_8015E634,&D_80103BE8,&D_80097130,
        &D_800963AC,&D_8006E770,&D_8006E774,&D_80092938};
    u32 *pairs[]={D_80105FD0,D_8015E674,D_80095F80,D_8009717C};
    for(int t=0;t<2048;t++){
        u32 expected[6],ep[4][4],oldret=random32(),oldout=random32();
        for(unsigned i=0;i<sizeof zeros/sizeof *zeros;i++)*zeros[i]=random32()|1;
        for(int i=0;i<6;i++){expected[i]=D_80096350[i]=random32();if(i<4)expected[i]=0;}
        for(int j=0;j<4;j++)for(int i=0;i<4;i++){ep[j][i]=pairs[j][i]=random32();if(i<2)ep[j][i]=0;}
        for(int i=0;i<3;i++){returns[i]=random32();outputs[i]=random32();}
        D_80096A78=oldret;D_801067A8[0]=oldout;D_80102208=0xFFFF;
        optional=t&1;D_80105D84=!optional;calls=0;func_80037EA0();
        assert(calls==3+optional && D_800928E0==returns[0] && D_800907E4==returns[1]);
        assert(D_800CF618[0]==outputs[0] && D_80095F90[0]==outputs[1]);
        assert(D_80096A78==(optional?returns[2]:oldret) && D_801067A8[0]==(optional?outputs[2]:oldout));
        assert(D_800970E8==16 && D_80090434==15 && D_80103898==30 && !D_80102208);
        for(unsigned i=0;i<sizeof zeros/sizeof *zeros;i++)assert(*zeros[i]==0);
        assert(!memcmp(expected,D_80096350,sizeof expected));
        for(int j=0;j<4;j++)assert(!memcmp(ep[j],pairs[j],sizeof ep[j]));
    }
    puts("Runtime asset/reset initializer: 2048 cases");
}
'''
VIEW = r'''
#include "src/c_targets/func_80007088.c"
u32 D_80097128,D_80096178,D_801001F4,D_8006D0A0;SceneObject *D_80096A50[8];
Camera D_80094A70[2];SceneObject *D_80105F18[1];Camera *volatile D_80100100;volatile u32 D_801067C4;
u32 D_80096170,D_80097174,D_8010227C;
CameraParams D_80094A08,D_8006C398,D_80102288,D_8006C20C,D_8015E698;
static CameraParams expected,backup;static CameraViewTask task;static int calls;
void func_80004420(void){}
void func_80004644(CameraParams *p){
    assert(calls++==0 && p==&D_80102288 && !memcmp(p,&expected,sizeof expected));
    assert(!memcmp(&D_8015E698,&backup,sizeof backup));p->pitch^=(s32)0xDEADBEEF;expected.pitch^=(s32)0xDEADBEEF;
}
void func_80048F2C(void){assert(calls++==1);}
void func_800059BC(void){assert(calls++==2);}
void func_80005D58(void){assert(calls++==3);}
CameraViewTask *func_80043E28(void (*a)(void),u32 b){assert(calls++==4 && a==func_80004420 && b==0x8C00);return &task;}
int main(void){
    static const u32 modes[]={0,1,2,3,4,0xFFFFFFFF,0x80000000,0x80000001};
    for(int t=0;t<2048;t++){
        for(int i=0;i<11;i++){
            ((u32 *)&D_80094A08)[i]=random32();((u32 *)&D_8006C398)[i]=random32();
            ((u32 *)&D_80102288)[i]=random32();((u32 *)&D_8006C20C)[i]=random32();((u32 *)&D_8015E698)[i]=random32();
        }
        CameraParams secondary=D_80094A08;expected=D_80102288;
        D_80096178=modes[t%8];D_80097128=t%8;D_80096A50[t%8]=(SceneObject *)(uintptr_t)random32();
        u32 counter=D_80096170=random32(),timer=D_80097174=random32(),mode=D_8010227C=random32();
        if(D_80096178==1){secondary=expected=D_8006C398;counter=timer=0;mode=6;}
        else if(D_80096178==2 || D_80096178==3){expected=D_8006C20C;mode=9;}
        backup=expected;CameraViewTask et;for(unsigned i=0;i<sizeof task;i++)((u8 *)&et)[i]=((u8 *)&task)[i]=random32();et.view=0;
        D_801001F4=D_8006D0A0=D_801067C4=123;D_80100100=(Camera *)(uintptr_t)123;calls=0;func_80007088();
        assert(calls==5 && !D_801001F4 && !D_8006D0A0 && !D_801067C4);
        assert(D_80100100==D_80094A70 && D_80105F18[0]==D_80096A50[t%8]);
        assert(D_80096170==counter && D_80097174==timer && D_8010227C==mode);
        assert(!memcmp(&D_80094A08,&secondary,sizeof secondary) && !memcmp(&D_80102288,&expected,sizeof expected));
        assert(!memcmp(&D_8015E698,&backup,sizeof backup) && !memcmp(&task,&et,sizeof et));
    }
    puts("View record copies/dispatch/default modes: 2048 cases");
}
'''
START = r'''
/* func_8002EBBC views D_80106000 as a Context pointer (32-bit layout, so this
   harness is built with -m32); alias that view. */
#define D_80106000 D_80106000_view
#include "src/c_targets/func_8002EBBC.c"
#undef D_80106000
#include "src/c_targets/func_8002EB90.c"
u32 D_80102210,D_8007F96C;u32 *D_80106000;
__asm__(".globl D_80106000_view\n.set D_80106000_view,D_80106000");
static u32 context[32],object[32],records[36],callback;static s32 delay;static int calls;
void func_8002ECEC(void){}
void func_80043EBC(u32 a,s32 b){assert(calls++==0 && a==callback && b==delay);}
int main(void){
    for(int t=0;t<2048;t++)for(int v=0;v<2;v++){
        u32 ec[32],eo[32];for(int i=0;i<32;i++){ec[i]=context[i]=random32();eo[i]=object[i]=random32();}
        for(int i=0;i<36;i++)records[i]=random32();
        records[1]=(records[1]&~6u)|(t&6);
        ec[5]=context[5]=(u32)(uintptr_t)object;ec[7]=context[7]=(u32)(uintptr_t)records;
        eo[22]=object[22]=(t&8)?(u32)(uintptr_t)context:0;
        D_80106000=context;D_80102210=(t&1)?3:(t&16)?0xFFFFFFFF:0;D_8007F96C=random32();
        callback=context[1];delay=-1;
        if(!v){
            int detach=D_80102210!=3;
            if(D_80102210==3){
                ec[8]=ec[10]=ec[11]=ec[12]=0;
                if(records[1]&4){ec[6]=0;ec[13]=object[8];}
                detach=!!(records[1]&6);callback=(u32)(uintptr_t)func_8002ECEC;delay=0;
            }
            if(detach && (t&8)){eo[22]=0;eo[5]&=~D_8007F96C;}
        }
        calls=0;if(v)func_8002EB90();else func_8002EBBC();
        assert(calls==1 && !memcmp(ec,context,sizeof ec) && !memcmp(eo,object,sizeof eo));
    }
    puts("Companion start and termination dispatch: 4096 cases");
}
'''
FOLLOWUP = r'''
/* func_8002F2FC views D_80106000 as a SoundZoneCtx pointer (32-bit layout, so
   this harness is built with -m32); alias that view. */
#define D_80106000 D_80106000_view
#include "src/c_targets/func_8002F2FC.c"
#undef D_80106000
u32 *D_80106000,D_8007F96C;s16 *D_80081830;s32 D_800D5924;
__asm__(".globl D_80106000_view\n.set D_80106000_view,D_80106000");
static u32 context[2][32],object[32],records[2][36],handle,callback;static s16 table[2][64];
static s32 delay;static int calls,updates,change;static u32 newindex;static s32 newlimit;
void func_8002F42C(void){}
void func_80048068(s32 a){
    assert((u32)a==handle && updates++==0);
    if(change){context[0][7]=(u32)(uintptr_t)records[1];context[0][8]=newindex;
        D_80106000=context[1];D_80081830=table[1];D_800D5924=newlimit;}
}
void func_80043EBC(u32 a,s32 b){assert(calls++==0 && a==callback && b==delay);}
int main(void){
    for(int t=0;t<4096;t++){
        u32 ec[2][32],eo[32];
        for(int i=0;i<32;i++){eo[i]=object[i]=random32();for(int j=0;j<2;j++)ec[j][i]=context[j][i]=random32();}
        for(int j=0;j<2;j++){
            for(int i=0;i<36;i++)records[j][i]=random32();
            for(int i=0;i<64;i++)table[j][i]=(s16)(random32()>>16);
        }
        u32 index=(t/4)%4;newindex=(index+1)%4;handle=t%4;
        ec[0][5]=context[0][5]=(u32)(uintptr_t)object;
        ec[0][7]=context[0][7]=(u32)(uintptr_t)records[0];ec[0][8]=context[0][8]=index;
        ec[0][10]=context[0][10]=handle;
        ec[0][11]=context[0][11]=(u32)(s32)table[0][handle*8+1];
        if(t&16)ec[0][11]=context[0][11]^=1;
        eo[22]=object[22]=(t&32)?(u32)(uintptr_t)context[0]:0;
        records[0][index*9+1]=(records[0][index*9+1]&~6u)|((t>>6)&6);
        records[1][newindex*9+1]=(records[1][newindex*9+1]&~2u)|((t>>8)&2);
        D_8007F96C=random32();D_80106000=context[0];D_80081830=table[0];
        D_800D5924=(s32)table[0][0]+((t&512)?1:0);newlimit=(s32)table[1][0]+((t&1024)?1:0);
        if(!(records[0][index*9+1]&4) && (t&32)){eo[22]=0;eo[5]&=~D_8007F96C;}
        int want_update=handle && !(t&16);change=!!(t&2048);int live=want_update&&change;
        u32 *record=records[live];u32 pos=live?newindex:index;
        s32 lim=live?newlimit:D_800D5924;
        if(live){ec[0][7]=(u32)(uintptr_t)records[1];ec[0][8]=newindex;}
        int ready=handle && (record[pos*9+1]&2) && table[live][0]<lim;
        if(ready){ec[live][3]|=1;callback=(u32)(uintptr_t)func_8002F42C;delay=0;}
        else{callback=ec[live][1];delay=-1;}
        calls=updates=0;func_8002F2FC();
        assert(calls==1 && updates==want_update && D_80106000==context[live]);
        assert(!memcmp(ec,context,sizeof ec) && !memcmp(eo,object,sizeof eo));
    }
    puts("Companion follow-up/live context and descriptor rereads: 4096 cases");
}
'''
SLOT = r'''
#include "src/c_targets/func_8004CFA4.c"
#include "src/c_targets/func_8004D030.c"
u32 D_8010227C[8],D_801067C4[8],D_8007F974,*D_80105F18[8],*D_80106000,D_800D52D8[8];u8 D_80094960;
static u32 object[32],context[16];static int stopped,dispatched;
void func_80043FF0(void){stopped++;}
void func_8004D088(void){dispatched++;}
int main(void){
    D_80106000=context;
    for(int t=0;t<2048;t++){
        u32 modes[8],pending[8],status[8],eo[32];
        for(int i=0;i<8;i++){modes[i]=D_8010227C[i]=random32();pending[i]=D_801067C4[i]=random32();status[i]=D_800D52D8[i]=random32();}
        for(int i=0;i<32;i++)eo[i]=object[i]=random32();
        int index=t%8;u32 mode=(t&8)?modes[index]:modes[index]^0xFFFFFFFF;
        pending[index]=modes[index]!=mode;modes[index]=mode;D_8007F974=random32();eo[5]&=~D_8007F974;
        D_80105F18[index]=object;stopped=dispatched=0;func_8004CFA4(mode,index);
        assert(stopped==1 && !memcmp(modes,D_8010227C,sizeof modes) && !memcmp(pending,D_801067C4,sizeof pending));
        assert(!memcmp(eo,object,sizeof eo));
        context[5]=index;D_80094960=t%256;u8 flags=(D_80094960&0xF1)|8;status[index]=2;
        func_8004D030();assert(dispatched==1 && D_80094960==flags && !memcmp(status,D_800D52D8,sizeof status));
    }
    puts("Slot transitions and mode-2 callback: 4096 cases");
}
'''
SELECTOR = r'''
#include <sys/mman.h>
#include "src/c_targets/func_8003E38C.c"
s32 D_8006DA10;u32 D_80102058,D_8010389C[4],D_801001AC[4],D_801001BC[4];
u32 D_8007F85C,D_8007F860,D_8007F868;
int main(void){
    u32 *arena=mmap((void *)0x90000000,0x10000,PROT_READ|PROT_WRITE,
                   MAP_PRIVATE|MAP_ANONYMOUS|MAP_FIXED_NOREPLACE,-1,0);
    assert(arena==(void *)0x90000000);
    static const s32 ids[]={-8,-1,0,7,-32768,32767,-32769,32768,0x7FFFFFFF,(s32)0x80000000u};
    for(int t=0;t<4096;t++){
        u32 object[9]={(u32)(t%4)<<8},position=random32();s32 id=ids[t%10];
        u32 head[3],nodes[3][4];int found=(t/4)%5;
        for(int j=0;j<3;j++){
            head[j]=(u32)(uintptr_t)(arena+j*256);
            for(int n=0;n<4;n++)nodes[j][n]=head[j]+32*(n+1);
            u32 *p=(u32 *)(uintptr_t)head[j];p[1]=nodes[j][0];
            for(int n=0;n<4;n++){
                p=(u32 *)(uintptr_t)nodes[j][n];p[1]=n==3?0:nodes[j][n+1];
                p[6]=((u32)id<<16)|0x8000;if(n!=found)p[6]^=1;
                p[5]=(t&32)?0x800:0;p[2]=(t&64)?0x90008000+j*4:123;
            }
        }
        D_8007F85C=head[0];D_8007F860=head[1];D_8007F868=head[2];
        u32 hint=(t&128)?0x9000F000:23;int cached=(t&256)!=0;
        s16 cached_id=cached?(s16)id:(s16)((u32)id+1);
        *(s16 *)(arena+0x3C00+6)=cached_id;
        D_8006DA10=(t/512)%6-1;D_80102058=random32();
        for(int i=0;i<4;i++){D_8010389C[i]=random32();D_801001AC[i]=random32();D_801001BC[i]=random32();}
        if(t&16){
            D_8010389C[0]=position+1;D_80102058=100;D_801001AC[0]=99;D_801001BC[0]=0;
        }
        int i=0;for(;i<D_8006DA10;i++){
            u32 delta=position-D_8010389C[i];if((s32)delta<0)delta+=D_80102058;
            delta-=D_801001AC[i];if((s32)delta<=(s32)D_801001BC[i])break;
        }
        u32 expected=(u32)id;
        if((t&128) && (s32)cached_id==id)expected=hint;
        else if(i!=D_8006DA10 && found<4){
            int j=(object[0]&0x200)?1:(object[0]&0x100)?0:2;
            expected=(t&32)&&(t&64)?0x90008000+j*4:nodes[j][found];
        }
        assert(func_8003E38C((TrackItem *)object,id,position,hint)==expected);
    }
    assert(munmap(arena,0x10000)==0);
    puts("Signed pointer/ID cache, range filter, list precedence: 4096 cases");
}
'''


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--draft", action="store_true")
    args = parser.parse_args()
    directory = "src/nonmatching/state" if args.draft else "src/c_targets"
    with tempfile.TemporaryDirectory(prefix="lifecycle-view-") as tmp:
        def run(name, harness, mutation=None):
            harness = harness.replace("src/c_targets", directory)
            if mutation:
                function, old, new = mutation
                relative = f"{directory}/func_{function}.c"
                source = (ROOT / relative).read_text()
                assert source.count(old) == 1, (function, old)
                altered = Path(tmp) / (name + "_mutant.c")
                altered.write_text(source.replace(old, new))
                harness = harness.replace(f'"{relative}"', f'"{altered}"')
            source, binary = Path(tmp) / (name + ".c"), Path(tmp) / name
            source.write_text(PRELUDE + harness)
            subprocess.run(["cc", *(["-m32"] if name in ("start", "followup", "detach_bit", "selector", "list_precedence", "range_boundary") else []), "-std=gnu99", "-O2", "-Wall", "-Wextra", "-Werror", "-no-pie",
                            "-fno-strict-aliasing", "-ffp-contract=off", "-fsanitize=undefined",
                            "-fno-sanitize-recover=all", "-I", str(ROOT), "-I", str(ROOT / "include"),
                            str(source), "-o", str(binary)], check=True)
            result = subprocess.run([str(binary)], cwd=tmp, capture_output=bool(mutation), text=True)
            if mutation:
                assert result.returncode != 0 and "Assertion" in result.stderr, (name, result.stderr)
            else:
                result.check_returncode()
        for name, harness in (("initializer", INITIALIZER), ("view", VIEW), ("start", START),
                              ("followup", FOLLOWUP), ("slot", SLOT), ("selector", SELECTOR)):
            run(name, harness)
        run("optional", INITIALIZER, ("80037EA0", "if (gLinkSession)", "if (!D_80105D84)"))
        run("copy_source", VIEW, ("80007088", "gCameraKeyParams=gCameraPreset5", "D_80094A08=D_8006C20C"))
        run("detach_bit", FOLLOWUP, ("8002F2FC", "].flags&4", "].flags&2"))
        run("list_precedence", SELECTOR, ("8003E38C", "if (second) node = gObjList200Ptr", "if (second) node = D_8007F85C"))
        run("range_boundary", SELECTOR, ("8003E38C", ">= (s32)flags", "> (s32)flags"))
        run("pending", SLOT, ("8004CFA4", "gCameraMode[index] == mode", "D_8010227C[index] != mode"))
        print("20480 cases passed; all 6 deliberate mutations rejected")


if __name__ == "__main__":
    main()
