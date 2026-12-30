#include "image.h"
#include "color.h"

#include <stdint.h>

/*
 * Databend Effect
 * ---------------
 * Concept: Emulates opening raw image bytes in a text/audio editor and
 * applying simple byte-level corruptions. We perform periodic scanline
 * shifting, selective byte-inversion streaks, and bitwise XOR/masking on
 * deterministic row bands to create raw digital glitch textures.
 */

static uint32_t db_hash(uint32_t x)
{
    x ^= x >> 16;
    x *= 0x45d9f3bu;
    x ^= x >> 16;
    x *= 0x45d9f3bu;
    x ^= x >> 16;
    return x;
}

int apply_databend(const Image *src, Image *dst)
{
    if (!src || !src->data || !dst) return -1;
    if (image_alloc_like(src, dst) != 0) return -1;

    const int w = src->width;
    const int h = src->height;

    for (int y = 0; y < h; ++y) {
        int band = y / 12;
        uint32_t r = db_hash((uint32_t)band * 2654435761u);
        int mode = (int)(r % 11u);

        int shift_x = 0;
        uint8_t xor_mask = 0;
        int swap_rb = 0;

        if (mode == 0) {
            shift_x = (int)((r >> 8) % 41u) - 20;
        } else if (mode == 1) {
            xor_mask = (uint8_t)((r >> 12) & 0x3Fu);
        } else if (mode == 2) {
            swap_rb = 1;
            shift_x = (int)((r >> 16) % 19u) - 9;
        }

        for (int x = 0; x < w; ++x) {
            int sx = (x + shift_x) % w;
            if (sx < 0) sx += w;

            uint8_t px[4];
            image_get_pixel(src, sx, y, px);

            if (xor_mask != 0) {
                px[0] ^= xor_mask;
                px[1] ^= (uint8_t)(xor_mask >> 1);
                px[2] ^= xor_mask;
            }
            if (swap_rb) {
                uint8_t tmp = px[0];
                px[0] = px[2];
                px[2] = tmp;
            }

            image_set_pixel(dst, x, y, px);
        }
    }

    return 0;
}
