/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;
typedef short s16;
typedef int s32;
typedef float f32;
extern s32 func_800532F8(u8);
extern s32 func_8005720C();
extern s32 func_8005724C();
extern s32 func_80057BA0(s32);
extern s32 func_80057BF8(s8 *, s32);
extern s32 func_80057CA4(u8 *, s32);

void func_8005328C(s8 arg0) {
    func_8005720C();
    func_80057BA0(3);
    func_80057BF8(&arg0, 1);
    func_8005724C();
}

void func_800532C8(void) {
    u8 sp1F;

    func_80057CA4(&sp1F, 1);
    func_800532F8(sp1F);
}
