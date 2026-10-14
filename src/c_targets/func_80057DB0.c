/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;
typedef short s16;
typedef int s32;
typedef unsigned long long u64;
typedef float f32;
extern s32 func_80051358(void);
extern s32 func_8005137C(s32);

void func_80057DB0(s32 handle, s32 arg1, s32 arg2)
{
    func_8005137C(handle);
}

void func_80057DD4(s32 arg0, s32 arg1)
{
    func_80051358();
}

void func_80057DF8(s32 handle, s32 arg1, s32 arg2)
{
    if (func_8005137C(handle) != 0) {
        func_8005137C(arg1);
    }
}
