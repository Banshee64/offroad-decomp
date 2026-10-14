/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;
typedef short s16;
typedef int s32;
typedef float f32;
extern s32 func_80051358();
extern s32 func_80054D90(s32, s32);
extern s32 func_80056108(s32, s32, s32);
extern s32 func_8005720C();
extern s32 func_8005724C();

void func_80056B58(s32 arg0, s32 arg1, s32 arg2, s32 arg3) {
    s32 temp_v0;

    if (func_80051358() != 0) {
        func_8005720C();
        temp_v0 = func_80054D90(arg0, arg1);
        if (temp_v0 != 0) {
            func_80056108(temp_v0, arg2, arg3);
        }
        func_8005724C();
    }
}
