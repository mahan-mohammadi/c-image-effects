#include "filters.h"
#include "image.h"
#include "color.h"

#include <stdint.h>

/* Simple deterministic xorshift32 PRNG for reproducible brush strokes. */
static uint32_t xorshift32(uint32_t *state)
{
    uint32_t x = *state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *state = x;
    return x;
}

/**
 * Pointillism Filter
 *
 * How it works:
 * 1. Initialize the destination canvas with a softened, warm-toned copy of
 *    the source image so no blank gaps remain between dots.
 * 2. Use a deterministic pseudo-random generator to scatter circular paint
 *    dabs across the image.
 * 3. Each dab samples the source color at its center and paints a small filled
 *    circle with subtle blending, producing an impressionist stippled texture.
 */
int apply_pointillism(const Image *src, Image *dst)
{
    if (!src || !dst || !src->data) {
        return -1;
    }
    if (image_alloc_like(src, dst) != 0) {
        return -1;
    }

    const int w = src->width;
    const int h = src->height;
    const Color canvas = { 238, 234, 224, 255 };

    /* Base coat: softly washed version of the original image. */
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            uint8_t px[4];
            image_get_pixel(src, x, y, px);
            Color orig = { px[0], px[1], px[2], px[3] };
            Color base = color_lerp(orig, canvas, 0.35f);
            uint8_t out[4] = { base.r, base.g, base.b, px[3] };
            image_set_pixel(dst, x, y, out);
        }
    }

    uint32_t rng = 0xC0FFEE42u;
    const int total_dots = (w * h) / 6;

    for (int i = 0; i < total_dots; i++) {
        int cx = (int)(xorshift32(&rng) % (uint32_t)w);
        int cy = (int)(xorshift32(&rng) % (uint32_t)h);
        int radius = 2 + (int)(xorshift32(&rng) % 4u); /* 2..5 pixels */
        int r2 = radius * radius;

        uint8_t sample[4];
        image_get_pixel(src, cx, cy, sample);
        Color dab = { sample[0], sample[1], sample[2], sample[3] };

        int y0 = clamp_int(cy - radius, 0, h - 1);
        int y1 = clamp_int(cy + radius, 0, h - 1);
        int x0 = clamp_int(cx - radius, 0, w - 1);
        int x1 = clamp_int(cx + radius, 0, w - 1);

        for (int y = y0; y <= y1; y++) {
            int dy = y - cy;
            for (int x = x0; x <= x1; x++) {
                int dx = x - cx;
                if (dx * dx + dy * dy <= r2) {
                    uint8_t cur_px[4];
                    image_get_pixel(dst, x, y, cur_px);
                    Color cur = { cur_px[0], cur_px[1], cur_px[2], cur_px[3] };
                    Color blended = color_lerp(cur, dab, 0.85f);
                    uint8_t out[4] = { blended.r, blended.g, blended.b, sample[3] };
                    image_set_pixel(dst, x, y, out);
                }
            }
        }
    }

    return 0;
}
