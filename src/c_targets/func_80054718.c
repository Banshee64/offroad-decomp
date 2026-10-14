/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;
typedef short s16;
typedef int s32;
typedef float f32;
extern void func_80054608(s32, s32, s32);
extern void func_800547D4(s32, s32, s32);
extern void func_80057CA4(void *, s32);

void func_80054718(s32 arg0)
{
    func_80054608(arg0, 0, 0);
}

void func_8005473C(s32 arg0, s32 arg1)
{
    func_80054608(arg0, 1, arg1);
}

void func_80054760(void)
{
    s32 a;

    func_80057CA4(&a, 4);
    func_800547D4(a, 0, 0);
}

void func_80054794(void)
{
    s32 a;
    s32 b;

    func_80057CA4(&b, 4);
    func_80057CA4(&a, 4);
    func_800547D4(a, 1, b);
}
