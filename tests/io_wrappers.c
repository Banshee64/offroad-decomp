#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "offroad_types.h"

typedef struct IoRecord { u32 unknown00, value; u16 code; u8 name[4], data[16]; } IoRecord;
extern int func_8004D5C0(void *, u32, u32, u8 *, u8 *, int *);
extern void func_8004D5F0(void);
extern int func_8004D65C(void *, u32, u32, u8 *, u8 *, int *);
extern int func_8004D694(int), func_8004D700(void), func_8004D728(void *, IoRecord *);
extern int func_8004D75C(int);
extern void func_8004D7CC(void *, u8 *, int *, int *);
extern int func_8004D85C(void *, u32), func_8004D88C(void *, u32), func_8004D8BC(void *);
extern int func_8004D8DC(void *, u32 *, void *), func_8004DB48(void *, u32 *, void *);
extern void func_8004DB7C(int);

u8 D_801067D8[32], D_80100148[8], D_800970D4[4], D_80092928[4][4];
u32 D_800839CC[4], D_800827F4[4];
u8 D_801037C0[4][104];
short D_80102250[4];
static int status, calls, status_byte;
static uintptr_t events[32][8];
#define P(value) ((uintptr_t)(value))
#define EVENT(id, ...) do { uintptr_t event_words[8] = {id, __VA_ARGS__}; \
    assert(calls < 32); memcpy(events[calls++], event_words, sizeof(event_words)); } while (0)
static void expect(int i, uintptr_t id, uintptr_t a, uintptr_t b, uintptr_t c,
                   uintptr_t d, uintptr_t e, uintptr_t f, uintptr_t g) {
    uintptr_t expected[8] = {id,a,b,c,d,e,f,g};
    assert(i < calls && memcmp(events[i], expected, sizeof(expected)) == 0);
}
int func_8005FBA0(void *a,u16 b,u32 c,u8 *d,u8 *e,int *f) {
    EVENT(1,P(a),b,c,P(d),P(e),P(f)); *f=37; return status;
}
int func_8005EAB0(void *a,u16 b,u32 c,u8 *d,u8 *e,int size,int *f) {
    EVENT(2,P(a),b,c,P(d),P(e),size,P(f)); *f=29; return status;
}
void func_80061EF0(void *a,void *b,int c) { EVENT(3,P(a),P(b),c); }
void func_800626A0(int a,void *b,int c) { EVENT(4,a,P(b),c); }
int func_8005E710(void *a,void *b,void *c) { EVENT(5,P(a),P(b),P(c)); return status; }
int func_8005EA50(int a) { EVENT(6,a); return status; }
int func_8005E460(void *a) { EVENT(7,P(a)); return status; }
int func_800623F0(void *a,void *b,int c) { EVENT(8,P(a),P(b),c); return status; }
void func_8005E4E0(void *a) {
    int i; EVENT(9,P(a));
    for(i=0;i<4;i++) D_80092928[i][2]=D_80092928[i][3]=(u8)status_byte;
}
int func_8005E500(void *a) { EVENT(10,P(a)); return status; }
int func_8005F0A0(void *a,u16 b,u32 c,void *d,void *e) {
    EVENT(11,P(a),b,c,P(d),P(e)); return status;
}
int func_8005F960(void *a,int b,void *c) {
    EVENT(12,P(a),b,P(c)); memset(c,b,32); return status+b;
}
int func_8005FD30(void *a,int *b) { EVENT(13,P(a),P(b)); *b=123; return status; }
int func_8005FE40(void *a,void *b,u32 c) { EVENT(14,P(a),P(b),c); return status; }
int func_800605D0(void *a,void *b,u32 c) { EVENT(15,P(a),P(b),c); return status; }
int func_8005FFF0(void *a) { EVENT(16,P(a)); return status; }
int func_800602B0(void *a) { EVENT(18,P(a)); return status; }
void func_800440E8(u32 a,u32 b) { EVENT(19,a,b); }
int func_8005F540(void *a,u32 b,int c,int d,int e,void *f) {
    EVENT(17,P(a),b,c,d,e,P(f)); return status;
}

int main(void) {
    u8 device[128], names[32], records[512];
    int result, count, out[16], i, seed, index;
    u32 file=0x87654321;
    IoRecord record={0,0xAABBCCDD,0xF123,{0},{0}};
    assert(offsetof(IoRecord,name)==10 && offsetof(IoRecord,data)==14 && sizeof(IoRecord)==32);
    for(seed=0;seed<256;seed++) {
        status=(seed%3)-1; status_byte=seed;
        calls=0; result=func_8004D5C0(device,0x12340000u+seed,file,names,names+16,&count);
        assert(result==status && count==37 && calls==1);
        expect(0,1,P(device),seed,file,P(names),P(names+16),P(&count),0);
        calls=0; result=func_8004D65C(device,0xFFFF0000u+seed,file,names,names+16,&count);
        assert(result==status && count==29 && calls==1);
        expect(0,2,P(device),seed,file,P(names),P(names+16),0x800,P(&count));
        calls=0; func_8004D5F0(); assert(calls==4);
        expect(0,3,P(D_801067D8),P(D_80100148),2,0,0,0,0);
        expect(1,4,5,P(D_801067D8),0,0,0,0,0);
        expect(2,5,P(D_801067D8),P(D_800970D4),P(D_80092928),0,0,0,0);
        expect(3,6,2,0,0,0,0,0,0);
        for(index=0;index<4;index++) {
            calls=0; assert(func_8004D694(index)==(seed==0) && calls==3);
            expect(0,7,P(D_801067D8),0,0,0,0,0,0);
            expect(1,8,P(D_801067D8),0,1,0,0,0,0);
            expect(2,9,P(D_80092928),0,0,0,0,0,0);
            calls=0; assert(func_8004D75C(index)==((seed&1)^1) && calls==3);
            expect(0,7,P(D_801067D8),0,0,0,0,0,0);
            expect(1,8,P(D_801067D8),0,1,0,0,0,0);
            expect(2,9,P(D_80092928),0,0,0,0,0,0);
        }
        calls=0; assert(func_8004D700()==status && calls==1);
        expect(0,10,P(D_801067D8),0,0,0,0,0,0);
        calls=0; assert(func_8004D728(device,&record)==status && calls==1);
        expect(0,11,P(device),record.code,record.value,P(record.data),P(record.name),0,0);
        calls=0; func_8004D7CC(device,records,out,&count); assert(calls==17);
        for(i=0;i<16;i++) {
            int j; assert(out[i]==status+i);
            expect(i,12,P(device),i,P(records+i*32),0,0,0,0);
            for(j=0;j<32;j++) assert(records[i*32+j]==i);
        }
        expect(16,13,P(device),P(&count),0,0,0,0,0);
        assert(count==(status?0:123));
        calls=0; assert(func_8004D85C(device,seed)==status && calls==1);
        expect(0,14,P(D_801067D8),P(device),seed,0,0,0,0);
        calls=0; assert(func_8004D88C(device,seed)==status && calls==1);
        expect(0,15,P(D_801067D8),P(device),seed,0,0,0,0);
        calls=0; assert(func_8004D8BC(device)==status && calls==1);
        expect(0,16,P(device),0,0,0,0,0,0);
        calls=0; assert(func_8004D8DC(device,&file,records)==status && calls==1);
        expect(0,17,P(device),file,0,0,0x800,P(records),0);
        calls=0; assert(func_8004DB48(device,&file,records)==status && calls==1);
        expect(0,17,P(device),file,1,0,0x800,P(records),0);
        for(index=0;index<4;index++) {
            for(i=0;i<4;i++) {
                D_800839CC[i]=seed&3; D_800827F4[i]=0xA5A5A5A5; D_80102250[i]=123;
            }
            calls=0; func_8004DB7C(index);
            assert(calls==((seed&3)?3:0));
            if(seed&3) {
                u32 id=0x5A000000u|((index+1)<<16);
                expect(0,15,P(D_801067D8),P(D_801037C0[index]),index,0,0,0,0);
                expect(1,18,P(D_801037C0[index]),0,0,0,0,0,0);
                expect(2,19,id,id,0,0,0,0,0);
            }
            for(i=0;i<4;i++) {
                assert(D_800827F4[i]==(i==index?0:0xA5A5A5A5));
                assert(D_80102250[i]==(i==index && (seed&3)?-1:123));
            }
        }
    }
    puts("PASS: 256 I/O scenarios, 14 routines, SDK arguments/order, status bytes, file walks, motor branches and returns");
    return 0;
}
