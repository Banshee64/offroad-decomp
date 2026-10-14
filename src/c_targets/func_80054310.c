/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;
typedef short s16;
typedef int s32;
typedef float f32;
typedef struct {
    s32 words[5];
} Params;

extern void func_80054398(s32, Params *);
extern void func_8005720C(void);
extern void func_8005724C(void);
extern void func_80057BA0(s32);
extern void func_80057BF8(void *, s32);
extern void func_80057CA4(void *, s32);

void func_80054310(s32 arg0, Params *arg1)
{
    func_8005720C();
    func_80057BA0(11);
    func_80057BF8(&arg0, 4);
    func_80057BF8(arg1, sizeof(Params));
    func_8005724C();
}

void func_8005435C(void)
{
    s32 a;
    Params p;

    func_80057CA4(&a, 4);
    func_80057CA4(&p, sizeof(Params));
    func_80054398(a, &p);
}
