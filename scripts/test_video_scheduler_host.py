#!/usr/bin/env python3
"""Synthetic video scheduling, restoration, and DMA worker boundary tests."""
from pathlib import Path
import subprocess
import tempfile
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules

ROOT = Path(__file__).resolve().parents[1]
VIDEO = r'''
#include <assert.h>
#include <stdio.h>
#define OFFROAD_HOST_TEST
#define func_8004FBD0 selector_probe
#define func_8004FE60 notify_probe
#include "src/c_targets/func_8004FAA8.c"
#undef func_8004FBD0
#define func_8004FE8C launch_probe
/* gFramebuffers (D_800971A8) is the {address, free} table; func_8004FAA8 also
   reads the free flags as D_800971AC[] (D_800971AC[2 * i] is [i].free). The
   second address keeps its own word, D_800971B0. */
#include "src/c_targets/func_8004FBD0.c"
#undef func_8004FE8C
#undef func_8004FE60
#include "src/c_targets/func_8004FD3C.c"
#include "src/c_targets/func_8004FE60.c"
#include "src/c_targets/func_8004FE8C.c"

void *volatile D_800849F4, *volatile D_800849F8, *volatile D_800849FC;
void *volatile D_800971B0;
Framebuffer D_800971A8[3]; /* -m32: address holds a pointer */
volatile s32 D_8012C518, D_801067CC, D_800849F0;
s32 D_80000300; /* osTvType */
volatile s32 D_800963A8, D_8012C220, D_80096998;
volatile u16 D_80094A64;
s16 D_800904B8; /* gAudioTaskRunning */
__asm__(".globl D_800971AC\n.set D_800971AC, D_800971A8 + 4");
OffroadOSTask D_80084A08;
#define D_80084A0C D_80084A08.flags
OSMesgQueue D_801039A0; /* gVideoQueue */
void (*D_80088390)(void); /* gTickCallback */
s32 D_800963D8, D_8006EC20, D_8012C208;
u32 D_800971A0, D_8009698C, D_80097134, D_800928D0;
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
s32 D_800839CC[2]; /* gRumblePresent */
static int events[32], count, cases, mutation;
static int task, frame0, frame1, other;
static void *current_frame, *launched;
static s32 selected;
static void event(int n) { assert(count < 32); events[count++] = n; }
void selector_probe(void) {
    assert(D_800849F8 == &task && !D_800849F4); event(1);
}
void notify_probe(void) { event(2); }
void *func_8005DB30(void) { event(3); return current_frame; }
void *func_800509CC(void) { event(4); return &other; }
static void callback(void) { event(5); }
void func_8005DAC0(void *p) { event(6); launched = p; }
void launch_probe(void *p) { event(7); launched = p; }
void func_8004FEC4(s32 slot) {
    assert(D_80084A0C == 0); selected = slot; event(8);
    if (mutation) D_80096998 = 27;
}
void func_8005E400(u8 black) {
    assert(black == 1 && D_800963D8 == 0); event(9);
}
void func_80052B18(void) {
    assert(D_8006EC20 == -1 && D_8012C208 == 1); event(10);
}
void func_8004DB7C(s32 value) { event(11 + value); }
s32 func_80062570(OSMesgQueue *q, OSMesg message, s32 block) {
    assert(q == &D_801039A0 && message == (OSMesg)4 && block == 1); event(13); return -1;
}
void func_80061EC0(void) { event(14); }
void func_8005D880(void *p) { assert(p == &task); event(15); }
void func_8005DA8C(void *p) { assert(p == &task); event(16); }
static void test_frames(void) {
    int pending, previous, frame, enabled, region, cb;
    for (pending=0;pending<2;pending++) for(previous=-1;previous<2;previous++)
    for(frame=-1;frame<2;frame++) for(enabled=0;enabled<2;enabled++)
    for(region=0;region<3;region++) for(cb=0;cb<2;cb++) {
        int pos=0;
        count=0; D_800849F4=pending?&task:0; D_800849F8=0;
        D_800971A8[0].address=(u32)&frame0; D_800971B0=&frame1;
        current_frame=frame<0?&other:frame?&frame1:&frame0;
        D_8012C518=previous; D_801067CC=83;
        D_800971AC[0]=D_800971AC[2]=0;
        D_800971AC[1]=D_800971AC[3]=0xabcdef;
        D_800849F0=enabled; D_80000300=region;
        D_80088390=cb?callback:0;
        func_8004FAA8();
        if(pending) assert(events[pos++]==1);
        assert(events[pos++]==3);
        if(frame!=previous) assert(events[pos++]==2);
        if(enabled) assert(events[pos++]==4);
        if(region && cb) assert(events[pos++]==5);
        assert(pos==count && D_8012C518==frame);
        assert(D_801067CC==(frame==previous?83:-1));
        assert(D_800971AC[0]==(u32)(frame!=previous && previous==0));
        assert(D_800971AC[2]==(u32)(frame!=previous && previous==1));
        assert(D_800971AC[1]==0xabcdef && D_800971AC[3]==0xabcdef);
        assert(D_800849F4==(enabled?&other:0)); cases++;
    }
}
static void test_selector(void) {
    int busy,pending,slot,yielded,display,ready,freebits,m;
    for(busy=0;busy<2;busy++) for(pending=0;pending<2;pending++)
    for(slot=-1;slot<2;slot++) for(yielded=0;yielded<2;yielded++)
    for(display=-1;display<2;display++) for(ready=-1;ready<3;ready++)
    for(freebits=0;freebits<4;freebits++) for(m=0;m<2;m++) {
        int chosen = freebits&1?0:freebits&2?1:-1;
        count=0; launched=0; selected=-77; mutation=m;
        D_800849FC=busy?&other:0; D_800849F8=pending?&task:0;
        D_800963A8=slot; D_80094A64=yielded; D_800904B8=9;
        D_8012C220=display; D_80096998=ready; D_80084A0C=71;
        D_800971AC[0]=freebits&1; D_800971AC[2]=(freebits>>1)&1;
        D_800971AC[1]=D_800971AC[3]=0xabcdef;
        func_8004FBD0();
        if(busy) { assert(!count && D_800849F8==(pending?&task:0)); }
        else if(pending) {
            assert(count==1 && events[0]==(slot>=0?6:7) && launched==&task);
            assert(D_800849FC==&task && !D_800849F8);
            assert(D_800904B8==(slot>=0?0:1));
            assert(D_80094A64==(slot>=0?1:yielded));
        } else if(yielded) {
            assert(count==1 && events[0]==7 && launched==&D_80084A08);
            assert(!D_80094A64);
        } else if(display<0 && slot<0 && ready>=0 && chosen>=0) {
            assert(count==2 && events[0]==8 && events[1]==7);
            assert(selected==ready && launched==&D_80084A08);
            assert(D_800963A8==ready && D_8012C220==chosen);
            assert(D_80096998==(m?27:-1) && !D_800971AC[chosen*2]);
        } else assert(!count);
        if(selected==-77) {
            assert(D_800963A8==slot && D_8012C220==display && D_80096998==ready);
            assert(D_80084A0C==71);
            assert(D_800971AC[0]==(u32)(freebits&1));
            assert(D_800971AC[2]==(u32)((freebits>>1)&1));
        }
        assert(D_800971AC[1]==0xabcdef && D_800971AC[3]==0xabcdef); cases++;
    }
}
static void test_restore(void) {
    int region,seed;
    for(region=-1;region<4;region++) for(seed=0;seed<256;seed++) {
        u32 a=0xffffffffU-(u32)seed,b=(u32)seed*97,c=(u32)seed*65537,d=0x81234567;
        count=0; D_80000300=region;
        D_800971A0=a; D_8009698C=b; D_80097134=c; D_800928D0=d;
        D_80084D60=D_80084D5C=D_80085620=D_8008561C=123;
        D_800851C0=D_800851BC=D_800851CC=D_800851D0=123;
        D_800963D8=9; D_8006EC20=6; D_8012C208=0;
        D_800839CC[0]=17; D_800839CC[1]=18;
        func_8004FD3C();
        assert(count==6 && events[0]==9 && events[1]==10);
        assert(events[2]==11 && events[3]==11 && events[4]==12 && events[5]==12);
        assert(D_80084D60==(region==1?a:123) && D_80084D5C==(region==1?b:123));
        assert(D_80085620==(region==2?a:123) && D_8008561C==(region==2?b:123));
        assert(D_800851C0==(region!=1&&region!=2?a:123));
        assert(D_800851BC==(region!=1&&region!=2?b:123));
        assert(D_800851CC==(region!=1&&region!=2?c:123));
        assert(D_800851D0==(region!=1&&region!=2?d:123));
        assert(!D_800839CC[0] && !D_800839CC[1]); cases++;
    }
}
int main(void) {
    test_frames(); test_selector(); test_restore();
    count=0; func_8004FE60(); assert(count==1 && events[0]==13); cases++;
    count=0; func_8004FE8C(&task);
    assert(count==3 && events[0]==14 && events[1]==15 && events[2]==16); cases++;
    printf("Video scheduler: %d synthetic cases passed\n",cases);
}
'''

DMA = r'''
#include <assert.h>
#include <setjmp.h>
#include <stdio.h>
#include <string.h>
#define OFFROAD_HOST_TEST
#include "src/c_targets/func_8004EDD0.c"
#include "src/c_targets/func_8004EF70.c"
#include "src/c_targets/func_8004F0CC.c"
#include "src/c_targets/func_8004EA88.c"
#include "src/c_targets/func_8004E9E0.c"
OffroadDmaRequestQueue D_80088384,D_8008837C;
volatile OffroadDmaRequest *volatile D_800849E0;
OSMesgQueue D_80105EE8;OSMesg D_80100134;OSThread D_80088398,D_800886C8;
OSMesg D_800970E0[1];OSThread D_80101D70;
u32 D_800928D0; /* gViSavedVStart; the DMA thread stack ends at it */
static OffroadDmaRequest nodes[9];
static jmp_buf stop;
static int receives,dispatched,limit,expected[8],events[8],event_count,cases;
static s32 mask;
OSIntMask func_80061B70(void) { return (OSIntMask)mask; }
OSIntMask func_80061DA0(OSIntMask v) { OSIntMask old=(OSIntMask)mask; mask=(s32)v; return old; }
s32 func_800623F0(OSMesgQueue *queue,OSMesg *message,s32 block) {
    assert(queue==&D_80105EE8 && message==&D_80100134 && block==1);
    if(receives==limit) longjmp(stop,1);
    assert(D_800849E0 && !(D_800849E0->flags&0x8000));
    receives++; return 0;
}
void func_8004EE74(volatile OffroadDmaRequest *request) {
    assert(dispatched<limit-1 && request==&nodes[expected[dispatched]]);
    assert(D_800849E0->flags&0x8000);
    dispatched++; D_800849E0=(OffroadDmaRequest *)request;
}
void func_800620A0(void) { events[event_count++]=1; }
void func_8004EFCC(void *p) { (void)p; assert(0); }
void func_80061EF0(OSMesgQueue *q,OSMesg *messages,s32 count) {
    assert(q==&D_80105EE8 && messages==D_800970E0 && count==1);
    events[event_count++]=2;
}
void func_80061F20(OSThread *thread,OSId id,void (*entry)(void *),void *arg,void *stack,OSPri priority) {
    assert(!arg);
    if(id==1) assert(thread==&D_80088398 && entry==func_8004EFCC && stack==&D_800886C8 && !priority);
    else assert(id==3 && thread==&D_80101D70 && entry==func_8004EDD0 && stack==&D_800928D0 && priority==50);
    events[event_count++]=3;
}
void func_800628B0(OSThread *p) { assert(p==&D_80088398 || p==&D_80101D70); events[event_count++]=4; }
void func_80041030(void) { events[event_count++]=5; }
static void link_queue(OffroadDmaRequestQueue *q,int start,int n) {
    int i;
    q->head=n?&nodes[start]:0; q->tail=n?&nodes[start+n-1]:0;
    for(i=0;i<n;i++) {
        nodes[start+i].prev=i?&nodes[start+i-1]:0;
        nodes[start+i].next=i+1<n?&nodes[start+i+1]:0;
    }
}
static void run_worker(int h,int n,unsigned flags) {
    int i;
    memset(nodes,0,sizeof(nodes));
    for(i=0;i<9;i++) nodes[i].flags=flags;
    link_queue(&D_80088384,1,h); link_queue(&D_8008837C,5,n);
    for(i=0;i<h;i++) expected[i]=i+1;
    for(i=0;i<n;i++) expected[h+i]=i+5;
    D_800849E0=&nodes[0]; receives=dispatched=0; limit=h+n+1; mask=0x123456;
    if(!setjmp(stop)) func_8004EDD0(0);
    assert(receives==limit && dispatched==h+n && !D_800849E0);
    assert(!D_80088384.head && !D_80088384.tail && !D_8008837C.head && !D_8008837C.tail);
    assert(nodes[0].flags==(flags|0x8000) && mask==0x123456);
    for(i=0;i<h+n;i++) assert(nodes[expected[i]].flags==(flags|0x8000));
    cases++;
}
int main(void) {
    int h,n,f;
    for(h=0;h<=4;h++) for(n=0;n<=4;n++) for(f=0;f<64;f++) run_worker(h,n,f);
    event_count=0; func_8004EF70();
    assert(event_count==3 && events[0]==1 && events[1]==3 && events[2]==4); cases++;
    event_count=0; func_8004F0CC(0);
    assert(event_count==4 && events[0]==2 && events[1]==3 && events[2]==4 && events[3]==5); cases++;
    printf("DMA completion/initialization: %d synthetic cases passed\n",cases);
}
'''


def main():
    with tempfile.TemporaryDirectory(prefix="video-scheduler-") as tmp:
        for name, harness in (("video", VIDEO), ("dma", DMA)):
            source, binary = Path(tmp) / f"{name}.c", Path(tmp) / name
            source.write_text(resolve_includes(harness))
            subprocess.run(["cc", "-m32", "-std=gnu99", "-O2", "-Wall", "-Wextra", "-Werror",
                            "-no-pie", "-fno-strict-aliasing", "-fsanitize=undefined",
                            "-fno-sanitize-recover=all", "-I", str(ROOT),
                            "-I", str(ROOT / "include"), str(source), "-o", str(binary)], check=True)
            subprocess.run([str(binary)], check=True)


if __name__ == "__main__":
    main()
