/**
 * mezzotint.c - Mezzotint engraving effect.
 *
 * Concept & Math:
 *   A mezzotint plate is roughened uniformly with a spiked "rocker" tool so
 *   that it prints a rich, velvety black; the artist then burnishes areas
 *   smooth to create midtones and luminous highlights.
 *   1. Rocker texture: A combination of fine deterministic grain and subtle
 *      crossed sinusoidal patterns simulates the rocked copper plate.
 *   2. Burnished thresholding: Luminance is compared against the rocker
 *      texture with a small soft transition to yield deep black shadows
 *      and velvety speckled midtones.
 */

#include "image.h"
#include "color.h"

#include <math.h>
#include <stdint.h>

static uint32_t hash2d(int x, int y)
{
    uint32_t h = (uint32_t)x * 2654435761u + (uint32_t)y * 1597334677u;
    h = (h ^ (h >> 14)) * 2246822519u;
    return h ^ (h >> 16);
}

static float hash_float(int x, int y)
{
    return (float)(hash2d(x, y) & 0x00FFFFFFu) / (float)0x01000000u;
}

int apply_mezzotint(const Image *src, Image *dst)
{
    if (!src || !src->data || !dst) return -1;
    if (image_alloc_like(src, dst) != 0) return -1;

    const Color ink   = {  16,  14,  18, 255 };
    const Color paper = { 238, 232, 220, 255 };

    const int w = src->width;
    const int h = src->height;

    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            size_t idx = pixel_index(src, x, y);
            const uint8_t *sp = &src->data[idx];

            float lum = rgb_luminance(sp[0], sp[1], sp[2]);

            /* Slightly deepen shadows for velvety mezzotint contrast */
            float toned = lum * lum * (1.25f - 0.25f * lum);
            toned = clamp_float(toned, 0.0f, 1.0f);

            /* Simulated rocked-plate grain + fine crosshatch */
            float rand_grain = hash_float(x, y);
            float cross = 0.5f + 0.25f * sinf((float)x * 1.4f + (float)y * 1.1f)
                               + 0.25f * sinf((float)x * 1.2f - (float)y * 1.3f);
            float texture = rand_grain * 0.72f + cross * 0.28f;

            float t = clamp_float((toned - texture + 0.14f) / 0.28f, 0.0f, 1.0f);
            Color c = color_lerp(ink, paper, t);

            dst->data[idx + 0] = c.r;
            dst->data[idx + 1] = c.g;
            dst->data[idx + 2] = c.b;
            dst->data[idx + 3] = sp[3];
        }
    }

    return 0;
}
