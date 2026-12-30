#include "image.h"
#include "color.h"
#include <stddef.h>
#include <stdint.h>

/**
 * Two-tone duotone print effect.
 *
 * How it works:
 * Duotone replaces the full color spectrum with a gradient between just two
 * colors: a dark "shadow" ink and a bright "highlight" ink. We convert each
 * pixel to its perceived brightness (Rec. 709 luminance), apply a subtle
 * smoothstep S-curve to boost midtone contrast, and linearly interpolate
 * between deep indigo (shadows) and warm amber (highlights).
 */
int apply_duotone(const Image *src, Image *dst)
{
    if (!src || !src->data || !dst) return 0;
    if (!image_alloc_like(src, dst)) return 0;

    const Color shadow    = {  20,  28,  92, 255 };
    const Color highlight = { 255, 198, 112, 255 };

    int y;
#ifdef _OPENMP
#pragma omp parallel for schedule(static)
#endif
    for (y = 0; y < src->height; ++y) {
        for (int x = 0; x < src->width; ++x) {
            uint8_t px[4];
            image_get_pixel(src, x, y, px);

            float lum = clamp_float(rgb_luminance(px[0], px[1], px[2]), 0.0f, 1.0f);
            /* Gentle S-curve (blend linear and smoothstep) for richer print contrast. */
            float s = lum * lum * (3.0f - 2.0f * lum);
            float t = 0.5f * lum + 0.5f * s;

            Color c = color_lerp(shadow, highlight, t);
            uint8_t out_px[4] = { c.r, c.g, c.b, px[3] };
            image_set_pixel(dst, x, y, out_px);
        }
    }

    return 1;
}
