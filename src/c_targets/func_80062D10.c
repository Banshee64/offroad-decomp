/* OFFROAD_TRAILING_ZERO_PADDING */
extern unsigned int func_80068F30(unsigned int address);
unsigned int func_80062D10(unsigned int address) {
    if (address >= 0x80000000U && address < 0xA0000000U) return address & 0x1FFFFFFF;
    if (address >= 0xA0000000U && address < 0xC0000000U) return address & 0x1FFFFFFF;
    return func_80068F30(address);
}
