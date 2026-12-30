/**
 * lithography.c - Stone lithography print effect.
 *
 * Concept & Math:
 *   Lithography transfers greasy crayon/tusche marks from a finely grained
 *   limestone slab onto rag paper. The result has soft, atmospheric tonal
 *   transitions, subtle limestone grain, and warm charcoal-sepia ink.
 *   1. Tonal compression: Luminance is mapped to a narrower, softer range
 *      so shadows stay velvety and highlights retain warm paper tone.
 *   2. Limestone grain: Multi-frequency value noise mimics the porous
 *      texture of the lithographic stone.
 *   3. Subtle contour emphasis: A light Sobel gradient darkens crayon edges.
 */

#include "image.h"
#include "color.h"

#include <math.h>
#include <stdint.h>

static uint32_t hash2d(int x, int y)
{
    uint32_t h = (uint32_t)x * 2654435761u ^ (uint32_t)y * 2246822519u;
    h = (h ^ (h >> 16)) * 0x45d9f3bu;
    return h ^ (h >> 16);
}

static float hash_float(int x, int y)
{
    return (float)(hash2d(x, y) & 0x00FFFFFFu) / (float)0x01000000u;
}

static float sample_lum(const Image *img, int x, int y)
{
    x = clamp_int(x, 0, img->width - 1);
    y = clamp_int(y, 0, img->height - 1);
    const uint8_t *p = &img->data[pixel_index(img, x, y)];
    return rgb_luminance(p[0], p[1], p[2]);
}

int apply_lithography(const Image *src, Image *dst)
{
    if (!src || !src->data || !dst) return -1;
    if (image_alloc_like(src, dst) != 0) return -1;

    const Color ink   = {  42,  38,  34, 255 };
    const Color paper = { 236, 228, 210, 255 };

    const int w = src->width;
    const int h = src->height;

    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            size_t idx = pixel_index(src, x, y);
            const uint8_t *sp = &src->data[idx];

            float lum = rgb_luminance(sp[0], sp[1], sp[2]);

            /* Gentle Sobel edge for crayon outline depth */
            float gx = sample_lum(src, x + 1, y) - sample_lum(src, x - 1, y);
            float gy = sample_lum(src, x, y + 1) - sample_lum(src, x, y - 1);
            float edge = sqrtf(gx * gx + gy * gy);

            /* Multi-scale limestone grain */
            float g_fine   = hash_float(x, y) - 0.5f;
            float g_coarse = hash_float(x >> 1, y >> 1) - 0.5f;
            float grain = (g_fine * 0.6f + g_coarse * 0.4f) * 0.18f;

            /* Soft tonal compression with edge darkening */
            float tone = clamp_float(0.08f + lum * 0.86f - edge * 0.35f + grain, 0.0f, 1.0f);
            Color c = color_lerp(ink, paper, tone);

            dst->data[idx + 0] = c.r;
            dst->data[idx + 1] = c.g;
            dst->data[idx + 2] = c.b;
            dst->data[idx + 3] = sp[3];
        }
    }

    return 0;
}
