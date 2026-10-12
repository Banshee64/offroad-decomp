#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "offroad_types.h"

typedef struct {
    u32 primaryMetadata, primaryAddress, secondaryMetadata, secondaryAddress;
} AssetDescriptor;

extern void func_80040DC0(void);
extern void func_80041004(void);
extern u32 func_80040DE8(const AssetDescriptor *, u32 *);
extern void func_80040E60(void);
extern u32 func_8004E858(u32 *);
extern void func_8004E890(u8 *);

u32 D_8006EBD0, D_8006EBD4, D_8006EBD8, D_8006EBDC;
int D_800963E0[12];
static u32 calls[2][3], callCount, salt;
static unsigned clearCalls;
static unsigned loaderCalls;
static int loaderIndex, loaderOverride;

void func_8004DFE8(int index, int dramOverride) {
    loaderCalls++;
    loaderIndex = index;
    loaderOverride = dramOverride;
}

u32 func_80040E3C(u32 address, u32 metadata) {
    assert(callCount == 1);
    calls[callCount][0] = 0;
    calls[callCount][1] = address;
    calls[callCount++][2] = metadata;
    return address ^ salt;
}

u32 func_80040E4C(u32 address, u32 metadata) {
    assert(callCount == 0);
    calls[callCount][0] = 1;
    calls[callCount][1] = address;
    calls[callCount++][2] = metadata;
    return address ^ salt;
}

void *func_80069800(void *block, int value, u32 size) {
    assert(value == 0 && size == 0x800);
    clearCalls++;
    return memset(block, value, size);
}

static u32 randomWord(void) {
    static u32 state = 0x613EC428;
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    return state;
}

int main(void) {
    unsigned iteration, i;
    for (iteration = 0; iteration < 256; iteration++) {
        u32 block[514], before[514], expected = 0;
        u8 bytes[0x802];
        D_8006EBD0 = randomWord(); D_8006EBD8 = randomWord();
        D_8006EBD4 = randomWord(); D_8006EBDC = randomWord();
        {
            u32 primary = D_8006EBD4, secondary = D_8006EBDC;
            func_80040DC0();
            assert(D_8006EBD0 == primary && D_8006EBD8 == secondary);
            assert(D_8006EBD4 == primary && D_8006EBDC == secondary);
        }
        loaderCalls = 0;
        func_80041004();
        assert(loaderCalls == 1 && loaderIndex == 4 && loaderOverride == 0);
        for (i = 0; i < 12; i++) D_800963E0[i] = randomWord();
        func_80040E60();
        for (i = 0; i < 12; i++) assert(D_800963E0[i] == 0);

        for (i = 0; i < 514; i++) {
            block[i] = iteration == 0 ? 0 : iteration == 1 ? ~0u : randomWord();
        }
        memcpy(before, block, sizeof(block));
        for (i = 0; i < 512; i++) if (i != 2) expected ^= block[i + 1];
        assert(func_8004E858(block + 1) == expected);
        assert(memcmp(before, block, sizeof(block)) == 0);
        block[3] ^= 0xF00DFACE;
        assert(func_8004E858(block + 1) == expected);

        memset(bytes, (int)(iteration | 1), sizeof(bytes));
        clearCalls = 0;
        func_8004E890(bytes + 1);
        assert(clearCalls == 1);
        assert(bytes[0] == (u8)(iteration | 1));
        assert(bytes[0x801] == bytes[0]);
        for (i = 0; i < 0x800; i++) {
            assert(bytes[i + 1] == (i >= 12 && i < 20 ? 1 : 0));
        }

        for (i = 0; i < 5; i++) {
            AssetDescriptor descriptor, expectedDescriptor;
            u32 external = 0xBADF00D, result, *output;
            descriptor.primaryMetadata = randomWord();
            descriptor.primaryAddress = randomWord();
            descriptor.secondaryMetadata = randomWord();
            descriptor.secondaryAddress = randomWord();
            expectedDescriptor = descriptor;
            salt = iteration & 1 ? randomWord() : 0;
            callCount = 0;
            output = i == 0 ? &external : i == 1 ? &descriptor.primaryMetadata :
                     i == 2 ? &descriptor.primaryAddress :
                     i == 3 ? &descriptor.secondaryMetadata : &descriptor.secondaryAddress;
            result = func_80040DE8(&descriptor, output);
            assert(callCount == 2);
            assert(calls[0][1] == expectedDescriptor.secondaryAddress);
            assert(calls[0][2] == expectedDescriptor.secondaryMetadata);
            if (i == 1) expectedDescriptor.primaryMetadata = calls[0][1] ^ salt;
            if (i == 2) expectedDescriptor.primaryAddress = calls[0][1] ^ salt;
            if (i == 3) expectedDescriptor.secondaryMetadata = calls[0][1] ^ salt;
            if (i == 4) expectedDescriptor.secondaryAddress = calls[0][1] ^ salt;
            assert(calls[1][1] == expectedDescriptor.primaryAddress);
            assert(calls[1][2] == expectedDescriptor.primaryMetadata);
            assert(result == (expectedDescriptor.primaryAddress ^ salt));
            assert(*output == (calls[0][1] ^ salt));
            assert(memcmp(&descriptor, &expectedDescriptor, sizeof(descriptor)) == 0);
        }
    }
    puts("asset/state semantics: 256 state/checksum/reset cases, 1280 descriptor alias cases passed");
    return 0;
}
