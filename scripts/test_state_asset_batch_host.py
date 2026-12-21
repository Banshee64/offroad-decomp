#!/usr/bin/env python3
"""Native behavior checks for the state/asset matching batch, with stubbed callees."""
import argparse
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
import sys
sys.path.insert(0, str(ROOT / "scripts"))
from c_modules import function_source, resolve_includes, mutate  # functions merged into modules
PRELUDE = r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <limits.h>
#define OFFROAD_HOST_TEST
static unsigned seed = 0x22551;
static unsigned random32(void) { seed = seed * 1664525u + 1013904223u; return seed; }
'''

STATE = r'''
#include "src/c_targets/func_800311E0.c"
#include "src/c_targets/func_80031364.c"
#include "src/c_targets/func_800313CC.c"
#include "src/c_targets/func_80040A78.c"
#include "src/c_targets/func_80044894.c"
RacerBody *D_80096A50[8];
s32 D_800876B4[8];
u32 D_80096378[8];
s32 D_80101B1C;
Racer D_80103BF0[8], record_expected[8];
RacerFunc D_80090440[8], D_80101F30[8];
u32 D_8007F970;
static u32 objects[8][24], expected[8][24];
static Racer model, model_expected;
static struct SceneObject *detached, *replacement_obj;
static u32 replacement;
static int calls, phase;
void func_8004471C(RacerBody *body) {
    u32 *object = (u32 *)body;
    assert(calls < 8 && object == objects[calls]);
    object[9] ^= 0x12345678;
    D_800876B4[calls] ^= 0xABCDEF;
    calls++;
}
void func_8004C4AC(struct SceneObject *id) {
    assert(id == detached && !(model.flags & 0x02000000));
    model.wheelObj = replacement_obj;
    model.wheel[1].groundObj = detached;
    calls++;
}
AnimState *func_800041AC(SceneObject *obj, s32 *value) {
    u32 *object = (u32 *)obj;
    assert(object == objects[0] && (u32)(uintptr_t)value == expected[0][21]);
    assert(phase == 0); phase = 1;
    object[21] ^= 0x1234;
    return (AnimState *)(uintptr_t)replacement;
}
void func_800448E8(SceneObject *obj) {
    u32 *object = (u32 *)obj;
    assert(object == objects[0]);
    assert(phase == ((expected[0][5] & D_8007F970) != 0));
    assert(object[22] == ((phase == 1) ? replacement : expected[0][22]));
    object[8] ^= 0x55;
    phase = 2;
}
int main(void) {
    for (int trial=0; trial<4096; trial++) {
        for (int i=0;i<8;i++) {
            D_80096A50[i]=(RacerBody *)objects[i]; D_800876B4[i]=random32();
            for(int j=0;j<24;j++) objects[i][j]=random32();
            memcpy(expected[i],objects[i],sizeof objects[i]);
            expected[i][9]^=0x12345678;
            expected[i][6]=((i%4)<<16)|0x2000;
            expected[i][7]=D_800876B4[i]^0xABCDEF;
        }
        calls=0; func_800311E0(); assert(calls==8);
        assert(!memcmp(objects,expected,sizeof objects));
        for(int i=0;i<8;i++) assert(D_80096378[i]==(u32)i);
        for(size_t i=0;i<sizeof D_80103BF0;i++) ((u8 *)D_80103BF0)[i]=random32();
        memcpy(record_expected,D_80103BF0,sizeof record_expected);
        RacerFunc a[8],b[8];
        for(int i=0;i<8;i++) a[i]=D_80090440[i]=(RacerFunc)(uintptr_t)random32(),b[i]=D_80101F30[i]=(RacerFunc)(uintptr_t)random32();
        D_80101B1C=trial%10-1;
        for(int i=0;i<D_80101B1C;i++) {
            a[i]=record_expected[i].physicsFunc; b[i]=record_expected[i].controlFunc;
            record_expected[i].physicsFunc=record_expected[i].controlFunc=0;
        }
        func_80031364();
        assert(!memcmp(record_expected,D_80103BF0,sizeof record_expected));
        assert(!memcmp(a,D_80090440,sizeof a) && !memcmp(b,D_80101F30,sizeof b));
        for(int i=0;i<D_80101B1C;i++) {
            D_80090440[i]=a[i]=(RacerFunc)(uintptr_t)random32(); D_80101F30[i]=b[i]=(RacerFunc)(uintptr_t)random32();
            record_expected[i].physicsFunc=a[i]; record_expected[i].controlFunc=b[i];
        }
        func_800313CC(); assert(!memcmp(record_expected,D_80103BF0,sizeof record_expected));
        for(size_t i=0;i<sizeof model;i++) ((u8 *)&model)[i]=random32();
        detached=model.wheelObj; replacement_obj=(struct SceneObject *)(uintptr_t)random32();
        for(int i=0;i<4;i++) if(trial & (1<<i)) model.wheel[i].groundObj=detached;
        memcpy(&model_expected,&model,sizeof model);
        model_expected.flags&=0xFDFFFFFF; model_expected.wheelObj=0;
        model_expected.wheel[1].groundObj=detached;
        for(int i=0;i<4;i++) if(model_expected.wheel[i].groundObj==detached) {
            model_expected.wheel[i].groundObj=0; model_expected.wheel[i].groundKey=-1;
        }
        calls=0; func_80040A78(&model); assert(calls==1);
        assert(!memcmp(&model,&model_expected,sizeof model));
        memcpy(expected[0],objects[0],sizeof objects[0]);
        D_8007F970=(trial&1)?UINT_MAX:0; replacement=random32(); phase=0;
        func_80044894((SceneObject *)objects[0]); assert(phase==2);
        if(expected[0][5]&D_8007F970) {
            expected[0][21]^=0x1234; expected[0][22]=replacement;
        }
        expected[0][8]^=0x55;
        assert(!memcmp(objects[0],expected[0],sizeof objects[0]));
    }
    puts("State/reset/attachment: 20480 cases passed");
}
'''

ASSET = r'''
#include "src/c_targets/func_8003CD20.c"
#include "src/c_targets/func_800332DC.c"
SheetDesc *D_8006EB10[16];
DrawSprite *D_8006EB34[16];
static SheetDesc sheets[16];
static DrawSprite sprites[16][2];
u32 D_8009708C,D_801001C8,D_800971B8,D_80090420,D_8010011C,D_8010012C;
s32 D_8015E63C;
DrawSprite *D_80096180;
float D_800963D0,D_800963D4;
volatile u32 D_80105D80,D_800970A4;
s32 D_801032EC,D_800963B4,D_801021B8,D_8012C20C,D_8015E638,D_80105EE0;
char *D_80088298;
char D_80087734[16];
static u32 selected_index, returned, out;
u32 func_80040DE8(SheetDesc *asset,u32 *output) {
    assert(asset==D_8006EB10[selected_index] && output==&D_801001C8);
    assert(D_8009708C==selected_index*2);
    *output=out;
    /* swap the sprite pointer: it must be read after the unpack */
    D_8006EB34[selected_index]=&sprites[selected_index][D_8006EB34[selected_index]==&sprites[selected_index][0]];
    D_800971B8=0; D_80090420=0; D_8010011C=1; D_8010012C=1;
    return returned;
}
int main(void) {
    for(int trial=0;trial<4096;trial++) {
        selected_index=trial%16; returned=random32(); out=random32();
        D_8006EB10[selected_index]=&sheets[random32()%16]; D_8006EB34[selected_index]=&sprites[selected_index][random32()&1];
        func_8003CD20(selected_index);
        assert(D_800971B8==returned && D_801001C8==out);
        assert(D_80096180==D_8006EB34[selected_index]);
        assert(D_80090420==5 && !D_8010011C && !D_8010012C && D_8015E63C==10);
        assert(D_800963D0==180.0f && D_800963D4==-154.0f);
        D_80105D80=D_801032EC=D_800963B4=D_801021B8=random32(); D_80088298=0;
        D_800970A4=D_8012C20C=D_8015E638=D_80105EE0=random32();
        func_800332DC();
        assert(D_80105D80==4 && D_801032EC==20);
        assert(D_80088298==D_80087734);
        assert(D_800963B4==256 && D_801021B8==352 && !D_800970A4);
        assert(D_8012C20C==352 && D_8015E638==256 && D_80105EE0==332);
    }
    puts("Asset/display initialization: 8192 cases passed");
}
'''

POOL = r'''
#include "src/c_targets/func_80038040.c"
SheetDesc D_801DF530,D_801E3180;
u32 D_80103B78,D_80105FA4;
u32 D_80097088,D_80096970;
s32 D_80096A34;
Particle D_800D4330[100],*D_800928E4,*D_80106720;
static int calls;
static u32 a,b,p,q,expected[1000];
u32 func_80040DE8(SheetDesc *asset,u32 *output) {
    if(calls++==0) {
        assert(asset==&D_801DF530 && output==&D_80103B78); *output=p; return a;
    }
    assert(calls==2 && asset==&D_801E3180 && output==&D_80105FA4);
    assert(D_80097088==a); *output=q;
    D_80096A34=17; D_80106720=(Particle *)99; return b;
}
int main(void) {
    for(int trial=0;trial<4096;trial++) {
        a=random32();b=random32();p=random32();q=random32();calls=0;
        for(int i=0;i<1000;i++) expected[i]=((u32 *)D_800D4330)[i]=random32();
        for(int i=0;i<99;i++) expected[i*10]=(u32)(uintptr_t)&D_800D4330[i+1];
        expected[990]=0;
        func_80038040();
        assert(calls==2 && D_80097088==a && D_80096970==b);
        assert(D_80103B78==p && D_80105FA4==q && !D_80096A34 && !D_80106720);
        assert(D_800928E4==D_800D4330 && !memcmp(expected,D_800D4330,sizeof expected));
        Particle *node=D_800928E4;
        for(int i=0;i<100;i++) { assert(node==&D_800D4330[i]); node=node->next; }
        assert(!node);
    }
    puts("Asset pool initialization: 4096 cases passed");
}
'''

DRAW = r'''
#include "src/c_targets/func_80030FD0.c"
#include "src/c_targets/func_80046C68.c"
#include "src/c_targets/func_80030C50.c"
#include "src/c_targets/func_8004CE2C.c"
#include "src/c_targets/func_80046B78.c"
volatile u32 D_800903BC[2];
u32 D_80102334;
s32 D_800D5920;
volatile s32 D_8012C1F0;
u8 D_80094960;
DrawBlit D_800D67F8, D_800CF630[16];
volatile s32 D_8015E5B0;
s32 D_8015E5B4;
s32 D_80082750;
s32 D_800D52E0;
s32 D_8010227C[8],D_801067C4[8];GameTask *D_80106000;
static int mode,calls,alternate,limit,change;
static u32 mask_a,mask_b,selected,context[8],snapshot[16*15];
static s32 handle,id;
void func_80040DC0(void) { assert(calls++==0 && D_800903BC[0]==mask_a && D_800903BC[1]==mask_b); D_80094960=255; }
void func_80006C50(void) { assert(calls++==1 && !D_80094960); }
void func_80004160(void) { assert(calls++==2); }
void func_800078D4(void) { assert(calls++==3); D_80102334=selected; }
void func_80015160(DrawBlit *blit) {
    u32 *cmd = (u32 *)blit;
    if(mode==1) {
        static const u32 expected[10]={0,0,0,0,511,0,511,399,0,399};
        assert(blit==&D_800D67F8 && !memcmp(cmd,expected,sizeof expected));
        assert(D_8015E5B0==1);
        if(calls==1) assert(alternate==(!D_80082750));
        for(int i=0;i<10;i++) cmd[i]=0xDEAD;
    } else {
        assert(mode==2 && blit==&D_800CF630[calls]);
        assert(cmd[0]==(snapshot[calls*15]|0x200));
        for(int i=1;i<15;i++) assert(cmd[i]==snapshot[calls*15+i]);
        if(change && calls==0) D_800D52E0=limit-1;
    }
    calls++;
}
void func_80048330(void) { assert(mode==1 && calls==1 && !D_80082750); alternate++; }
void func_8004CE80(u32 index) { assert(index==selected && !D_8010227C[index] && D_801067C4[index]==1); calls++; }
void func_80043FF0(void) { assert(calls++==1); }
s32 func_800469E0(Racer *arg) { assert(arg==(Racer *)(uintptr_t)(u32)id); calls++; return handle; }
void func_8004DC50(u32 a,s16 b,s16 c,s16 d,u16 e,u16 f,u16 g,u16 h,u16 i) {
    assert(a==(u32)handle && b==10 && c==6 && d==2 && e==1 && f==1 && g==1 && h==1 && i==1);
    assert(calls++==1);
}
int main(void) {
    for(int trial=0;trial<4096;trial++) {
        D_800903BC[0]=random32();D_800903BC[1]=random32(); mask_a=D_800903BC[0]&0xC083;mask_b=D_800903BC[1]&0xC083;
        selected=random32(); calls=0; func_80030FD0();
        assert(calls==4 && !D_8012C1F0 && D_800D5920==(s32)(selected&2));
        mode=1;calls=alternate=0;D_80082750=trial&1;D_8015E5B0=D_8015E5B4=0;
        u32 *quad=(u32 *)&D_800D67F8;
        for(int i=0;i<12;i++) quad[i]=random32();
        u32 guard0=quad[10],guard1=quad[11];
        assert(func_80046C68()==0 && calls==2 && D_8015E5B4==1);
        assert(quad[10]==guard0 && quad[11]==guard1);
        mode=2;calls=0;change=trial&1;limit=2+trial%12;
        D_800D52E0=trial%16;
        if(change) D_800D52E0=2;
        int expected_calls=change?limit:(int)D_800D52E0;
        for(int i=0;i<16*15;i++) snapshot[i]=((u32 *)D_800CF630)[i]=random32();
        func_80030C50(); assert(calls==expected_calls && !D_800D52E0);
        for(int i=0;i<expected_calls;i++) snapshot[i*15]|=0x200;
        assert(!memcmp(snapshot,D_800CF630,sizeof snapshot));
        selected=trial%8;D_80106000=(GameTask *)context;context[5]=selected;
        for(int i=0;i<8;i++) D_8010227C[i]=17,D_801067C4[i]=19;
        calls=0;func_8004CE2C();assert(calls==2);
        for(int i=0;i<8;i++) assert((u32)D_8010227C[i]==((u32)i==selected?0u:17u) && (u32)D_801067C4[i]==((u32)i==selected?1u:19u));
        handle=(trial%3==0)?-1:(s32)random32();id=(s32)random32();calls=0;
        func_80046B78((Racer *)(uintptr_t)(u32)id);assert(calls==(handle==-1?1:2));
    }
    puts("Draw/reset/dispatch: 20480 cases passed");
}
'''

TEXT = r'''
#include "src/c_targets/func_80030A18.c"
#include "src/c_targets/func_80030A94.c"
char D_80106788[16],D_80087584[8];
s32 D_801033E0;
static int digits,draws;
static s32 want_x,want_y;
static char expected[32];
s32 func_80030D98(const char *s) { return strlen(s); }
void func_80030CDC(char *dest,const char *src) { strcpy(dest,src); }
void func_80030718(char **text,u32 value) {
    assert(value>0); digits++;
    do { *--*text='0'+value%10;value/=10; } while(value);
}
void func_8002FDD0(s32 x,s32 y,const char *text) {
    assert(x==want_x && y==want_y && D_801033E0==0x40);
    assert(!strcmp(text,expected)); draws++; D_801033E0=99;
}
int main(void) {
    for(int trial=0;trial<4096;trial++) {
        s32 value=(s32)random32();
        if(trial%8==0)value=0;
        if(trial%8==1)value=INT_MIN;
        if(trial%8==2)value=INT_MAX;
        strcpy(D_80087584,(trial&1)?"":"pts");
        snprintf(expected,sizeof expected,"%d%s",value>0?value:0,D_80087584);
        memset(D_80106788,0x7A,sizeof D_80106788);digits=0;
        char *text=func_80030A18(value,D_80087584);
        assert(text==D_80106788+15-strlen(expected) && !strcmp(text,expected));
        assert(digits==(value>0) && D_80106788[0]==0x7A);
        snprintf(expected,sizeof expected,"$%d%s",value>0?value:0,D_80087584);
        want_x=(s32)random32();want_y=(s32)random32();draws=0;
        func_80030A94(want_x,want_y,value);
        assert(draws==1 && !D_801033E0);
    }
    puts("Numeric suffix and currency composition: 8192 cases passed");
}
'''


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--draft", action="store_true", help="Test working copies before promotion")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(prefix="state-asset-batch-") as tmp:
        def compile_harness(name, harness):
            source, binary = Path(tmp) / (name + ".c"), Path(tmp) / name
            source.write_text(resolve_includes(PRELUDE + harness))
            # ObjAdd and ParticleInit take the shared SceneObject/AnimState/Particle
            # records, laid over u32 words as on the target: build those with -m32.
            subprocess.run(["cc", *(["-m32"] if name in ("state", "pool", "pool_link") else []), "-std=gnu99", "-O2", "-Wall", "-Wextra", "-Werror",
                            "-no-pie", "-fno-strict-aliasing", "-ffp-contract=off",
                            "-fsanitize=undefined", "-fno-sanitize-recover=all",
                            "-I", str(ROOT), "-I", str(ROOT / "include"),
                            str(source), "-o", str(binary)], check=True)
            return binary

        for name, harness in (("state", STATE), ("asset", ASSET), ("pool", POOL),
                              ("draw", DRAW), ("text", TEXT)):
            if args.draft:
                harness = harness.replace("src/c_targets/", "src/nonmatching/state/")
            binary = compile_harness(name, harness)
            subprocess.run([str(binary)], cwd=tmp, check=True)

        mutations = (
            ("ground_key", STATE, "80040A78", "racer->wheel[i].groundKey = -1;", "racer->wheel[i].groundKey = 0;"),
            ("pool_link", POOL, "80038040", "next = pool + 99;", "next = pool + 98;"),
            ("queue_reread", DRAW, "80030C50", "while (--gTextQuadCount != -1) {",
             "s32 cached = D_800D52E0;\n    while ((D_800D52E0 = --cached) != -1) {"),
        )
        for name, harness, function, old, new in mutations:
            if args.draft:
                path = f"src/nonmatching/state/func_{function}.c"
                original = (ROOT / path).read_text()
                assert original.count(old) == 1, (name, "mutation anchor changed")
                changed = Path(tmp) / (name + "_source.c")
                changed.write_text(original.replace(old, new))
                harness = harness.replace("src/c_targets/", "src/nonmatching/state/")
                harness = harness.replace(f'"{path}"', f'"{changed}"')
            else:
                harness = mutate(harness, f"func_{function}", old, new)
            binary = compile_harness(name, harness)
            result = subprocess.run([str(binary)], cwd=tmp, capture_output=True, text=True)
            assert result.returncode != 0 and "Assertion" in result.stderr, (name, result.stderr)
        print("State/asset tests reject all 3 deliberate mutations")


if __name__ == "__main__":
    main()
