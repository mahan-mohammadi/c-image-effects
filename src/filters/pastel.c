#include "image.h"
#include "color.h"

#include <stddef.h>
#include <stdint.h>

/**
 * Directional hash returning a value in [-1.0, 1.0] to mimic chalk strokes
 * dragged across textured pastel paper.
 */
static float chalk_grain(int x, int y)
{
    int sx = x / 2;
    uint32_t n = (uint32_t)(sx * 374761393 + y * 668265263);
    n = (n ^ (n >> 13)) * 1274126177u;
    n = n ^ (n >> 16);
    return ((float)(n & 0xFFFFu) / 32767.5f) - 1.0f;
}

/**
 * Pastel Effect
 *
 * Emulates soft chalk pastels on toothy paper:
 * 1. Powdery softening: a light box blur reduces harsh digital detail.
 * 2. Chalky palette lift: blends softened colors toward a warm off-white
 *    chalk tone and lifts shadows using `color_lerp`.
 * 3. Paper tooth: adds subtle horizontally streaked grain to evoke dry chalk
 *    resting on textured paper fibers.
 */
int apply_pastel(const Image *src, Image *dst)
{
    if (!src || !src->data || !dst) {
        return -1;
    }
    if (image_alloc_like(src, dst) != 0) {
        return -1;
    }

    const int radius = 2;
    const int w = src->width;
    const int h = src->height;
    const Color chalk_white = {248, 244, 236, 255};

    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            float sum_r = 0.0f;
            float sum_g = 0.0f;
            float sum_b = 0.0f;
            int count = 0;

            for (int dy = -radius; dy <= radius; ++dy) {
                int ny = clamp_int(y + dy, 0, h - 1);
                for (int dx = -radius; dx <= radius; ++dx) {
                    int nx = clamp_int(x + dx, 0, w - 1);
                    uint8_t px[4];
                    image_get_pixel(src, nx, ny, px);
                    sum_r += (float)px[0];
                    sum_g += (float)px[1];
                    sum_b += (float)px[2];
                    count++;
                }
            }

            float inv = 1.0f / (float)count;
            float r = sum_r * inv;
            float g = sum_g * inv;
            float b = sum_b * inv;

            /* Slightly desaturate for a soft, dusty pigment feel */
            float lum = 0.2126f * r + 0.7152f * g + 0.0722f * b;
            const float sat = 0.78f;
            r = lum + (r - lum) * sat;
            g = lum + (g - lum) * sat;
            b = lum + (b - lum) * sat;

            uint8_t src_px[4];
            image_get_pixel(src, x, y, src_px);

            /* Blend toward warm chalk white to lift shadows */
            Color base = {to_u8(r), to_u8(g), to_u8(b), src_px[3]};
            Color lifted = color_lerp(base, chalk_white, 0.26f);

            /* Subtle dry chalk texture */
            float grain = chalk_grain(x, y) * 10.0f;

            uint8_t out[4];
            out[0] = to_u8((float)lifted.r + grain);
            out[1] = to_u8((float)lifted.g + grain);
            out[2] = to_u8((float)lifted.b + grain);
            out[3] = src_px[3];

            image_set_pixel(dst, x, y, out);
        }
    }

    return 0;
}
