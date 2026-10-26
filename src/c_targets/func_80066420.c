/* OFFROAD_TRAILING_ZERO_PADDING */
extern char D_80087F1C;
extern char D_80087F20;
extern int func_80069150(void);
extern void func_80062DC0(void *file, void *line, int error);
int func_80066420(unsigned int address, unsigned int value) {
    if (address & 3) func_80062DC0(&D_80087F1C, &D_80087F20, 0x34);
    if (func_80069150()) return -1;
    *(volatile unsigned int *)(0xA0000000 | address) = value;
    return 0;
}
