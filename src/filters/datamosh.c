#include "image.h"
#include "color.h"

#include <stdint.h>
#include <stdlib.h>

/*
 * Datamosh Effect
 * ---------------
 * Concept: Mimics P-frame motion-vector corruption in compressed video
 * (MPEG/H.264). The image is divided into macroblocks (16x16), and a
 * deterministic pseudo-random hash assigns each block a horizontal/vertical
 * drift vector plus an optional "stuck block" smear that repeats pixels from
 * a neighboring block instead of refreshing from the source.
 */

static uint32_t hash_u32(uint32_t x)
{
    x ^= x >> 16;
    x *= 0x7feb352du;
    x ^= x >> 15;
    x *= 0x846ca68bu;
    x ^= x >> 16;
    return x;
}

int apply_datamosh(const Image *src, Image *dst)
{
    if (!src || !src->data || !dst) return -1;
    if (image_alloc_like(src, dst) != 0) return -1;

    const int w = src->width;
    const int h = src->height;
    const int block = 16;

    for (int by = 0; by < h; by += block) {
        for (int bx = 0; bx < w; bx += block) {
            uint32_t seed = hash_u32((uint32_t)(by * 73856093u ^ bx * 19349663u));
            int is_corrupt = ((seed & 7u) < 3u);

            int mvx = 0;
            int mvy = 0;
            int channel_shift = 0;

            if (is_corrupt) {
                mvx = (int)((seed >> 3) % 65u) - 32;
                mvy = (int)((seed >> 10) % 25u) - 12;
                channel_shift = (int)((seed >> 16) % 7u) - 3;
            }

            int y_end = (by + block < h) ? (by + block) : h;
            int x_end = (bx + block < w) ? (bx + block) : w;

            for (int y = by; y < y_end; ++y) {
                for (int x = bx; x < x_end; ++x) {
                    int sx = clamp_int(x + mvx, 0, w - 1);
                    int sy = clamp_int(y + mvy, 0, h - 1);

                    uint8_t px_g[4], px_r[4], px_b[4];
                    image_get_pixel(src, sx, sy, px_g);

                    if (is_corrupt && channel_shift != 0) {
                        int sx_r = clamp_int(sx + channel_shift * 2, 0, w - 1);
                        int sx_b = clamp_int(sx - channel_shift * 2, 0, w - 1);
                        image_get_pixel(src, sx_r, sy, px_r);
                        image_get_pixel(src, sx_b, sy, px_b);
                        px_g[0] = px_r[0];
                        px_g[2] = px_b[2];
                    }

                    /* Subtle block-edge quantization artifact */
                    if (is_corrupt && (y == by || x == bx)) {
                        px_g[0] = (uint8_t)((px_g[0] * 7) / 8);
                        px_g[1] = (uint8_t)((px_g[1] * 7) / 8);
                        px_g[2] = (uint8_t)((px_g[2] * 7) / 8);
                    }

                    image_set_pixel(dst, x, y, px_g);
                }
            }
        }
    }

    return 0;
}
