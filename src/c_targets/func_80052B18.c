/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;
typedef short s16;
typedef int s32;
typedef float f32;
extern s32 func_80052A28(s32, s32);
extern s32 func_80052BB4(s32, s32);
extern s32 func_80057CA4(s32 *, s32);

void func_80052B18(void) {
    func_80052A28(0, 0);
}

void func_80052B3C(s32 arg0) {
    func_80052A28(1, arg0);
}

void func_80052B60(void) {
    func_80052BB4(0, 0);
}

void func_80052B84(void) {
    s32 sp1C;

    func_80057CA4(&sp1C, 4);
    func_80052BB4(1, sp1C);
}
