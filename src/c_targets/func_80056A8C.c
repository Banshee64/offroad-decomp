/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;
typedef short s16;
typedef int s32;
typedef float f32;
extern s32 func_80056B58(s32, s32, s32, s32);
extern s32 func_8005720C();
extern s32 func_8005724C();
extern s32 func_80057BA0(s32);
extern s32 func_80057BF8(s32 *, s32);
extern s32 func_80057CA4(s32 *, s32);

void func_80056A8C(s32 arg0, s32 arg1, s32 arg2, s32 arg3) {
    func_8005720C();
    func_80057BA0(4);
    func_80057BF8(&arg0, 4);
    func_80057BF8(&arg1, 4);
    func_80057BF8(&arg2, 4);
    func_80057BF8(&arg3, 4);
    func_8005724C();
}

void func_80056AF8(void) {
    s32 sp24;
    s32 sp20;
    s32 sp1C;
    s32 sp18;

    func_80057CA4(&sp24, 4);
    func_80057CA4(&sp20, 4);
    func_80057CA4(&sp1C, 4);
    func_80057CA4(&sp18, 4);
    func_80056B58(sp24, sp20, sp1C, sp18);
}
