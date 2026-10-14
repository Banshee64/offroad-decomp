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
extern s32 D_8008DF50;
extern s32 func_8005B5F8(void);
extern void func_8005B668(void);
extern s32 func_8005BE34(s32, s32);
extern void func_8005BEC0(s32);

s32 func_8005C15C(s32 start, s32 count, s32 base)
{
    s32 total = 0;
    s32 id;

    if (D_8008DF50 != 0) {
        if (func_8005B5F8() == 0) {
            return 0;
        }
        id = start;
        if (count == 0) {
            return 0;
        }
        while (count--) {
            total += func_8005BE34(id, base + total);
            id++;
        }
        func_8005B668();
    }
    return total;
}

s32 func_8005C20C(s32 start, s32 count)
{
    s32 id;
    s32 result = 0;

    if (D_8008DF50 != 0) {
        if (count == 0) {
            return 0;
        }
        id = start;
        while (count--) {
            result = 1;
            func_8005BEC0(id);
            id++;
        }
    }
    return result;
}
