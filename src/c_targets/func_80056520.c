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
extern void func_80055F90(void *, s32);
extern void func_80056618(s32, s32, u8, u8);
extern void func_80056A8C(s32, s32, s32, void (*)(void *, s32));
extern void func_8005720C(void);
extern void func_8005724C(void);
extern void func_80057BA0(s32);
extern void func_80057BF8(void *, s32);
extern void func_80057CA4(void *, s32);

void func_80056520(s32 arg0, s32 arg1, u16 value)
{
    func_80056A8C(arg0, arg1, value, func_80055F90);
}

void func_8005654C(s32 arg0, s32 arg1, u8 arg2, u8 arg3)
{
    func_8005720C();
    func_80057BA0(5);
    func_80057BF8(&arg0, 4);
    func_80057BF8(&arg1, 4);
    func_80057BF8(&arg2, 1);
    func_80057BF8(&arg3, 1);
    func_8005724C();
}

void func_800565B8(void)
{
    s32 a;
    s32 b;
    u8 c;
    u8 d;

    func_80057CA4(&a, 4);
    func_80057CA4(&b, 4);
    func_80057CA4(&c, 1);
    func_80057CA4(&d, 1);
    func_80056618(a, b, c, d);
}
