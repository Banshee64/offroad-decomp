/* Standalone diagnostic using an external, unmodified angrylion-rdp-plus
 * checkout. Tests raw CI4 indices before palette/filtering, not a full frame.
 * Build with -I <checkout>/src/core and function/data section GC. */
#include "n64video.c"
#include <stdarg.h>

void offroad_ci4_tile_commands(const uint32_t *, uint32_t *);

void msg_error(const char *format, ...) {
    va_list args;
    va_start(args, format);
    vfprintf(stderr, format, args);
    va_end(args);
    exit(2);
}

void msg_warning(const char *format, ...) {
    (void)format;
}

int main(void) {
    static uint8_t memory[0x800000];
    static struct rdp_state state;
    unsigned cases = 0, samples = 0, shifted = 0, overlapping = 0;
    config.gfx.rdram = memory;
    config.gfx.rdram_size = sizeof(memory);
    rdram_init();
    /* Each nibble encodes its source column and row, so a one-texel shift
     * differs from a row shift. Include odd/even T to exercise TMEM swaps. */
    for (unsigned t = 0; t < 16; t++) {
        for (unsigned s = 0; s < 256; s += 2) {
            uint8_t value = (((s + 3 * t) & 15) << 4) | ((s + 1 + 3 * t) & 15);
            rdram_write_idx8(0x1000 + t * 128 + s / 2, value);
        }
    }
    for (unsigned left = 0; left < 224; left++) {
        for (unsigned width = 2; width <= 32; width++) {
            /* Widths 16n+1 exceed this game's floor(width/2)-based line
             * stride. They need a separate overlapping-row experiment. */
            if (width > (((width / 2 + 7) / 8) * 16)) {
                overlapping += 2;
                continue;
            }
            for (unsigned top = 0; top < 2; top++) {
                uint32_t args[6] = {0x80001000, top, left, top + 3, left + width - 1, 0x80010000};
                uint32_t words[26];
                memset(&state, 0, sizeof(state));
                offroad_ci4_tile_commands(args, words);
                rdp_set_texture_image(&state, words);
                rdp_set_tile(&state, words + 2);
                rdp_load_tile(&state, words + 6);
                rdp_set_tile(&state, words + 10);
                rdp_set_tile_size(&state, words + 12);
                for (unsigned t = 0; t < 4; t++) {
                    for (unsigned s = 0; s < width; s++) {
                        struct color color;
                        fetch_texel(&state, &color, s, t, 0);
                        unsigned expected = (((left & ~1u) + s) + 3 * (top + t)) & 15;
                        if ((unsigned)color.r != expected) {
                            fprintf(stderr, "Unexpected fetch left=%u width=%u top=%u s=%u t=%u got=%d expected=%u\n",
                                    left, width, top, s, t, color.r, expected);
                            return 1;
                        }
                        samples++;
                    }
                }
                cases++;
                shifted += left & 1;
            }
        }
    }
    printf("{\"cases\":%u,\"samples\":%u,\"odd_left_cases\":%u,\"overlapping_stride_cases_excluded\":%u,\"mismatches\":0}\n",
           cases, samples, shifted, overlapping);
    return 0;
}
