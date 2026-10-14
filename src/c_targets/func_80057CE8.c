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
extern void (*D_80084B40[])(void);
extern s32 D_80084B7C;
extern s32 D_80084B80;
extern u8 *D_80084B84;
extern u8 D_8008B8D0[];
extern u8 D_8008D8D0[];
extern u8 *D_8008DAD0;
extern void func_8005720C(void);
extern void func_8005724C(void);

/* Run the queued commands, then reset the queue. */
void func_80057CE8(void)
{
    s32 i;

    D_80084B80 = 0;
    D_8008DAD0 = D_8008B8D0;
    for (i = 0; i < D_80084B7C; i++) {
        D_80084B40[D_8008D8D0[i]]();
    }
    func_8005720C();
    D_80084B7C = 0;
    D_80084B84 = D_8008B8D0;
    func_8005724C();
}
