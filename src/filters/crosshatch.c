#include "filters.h"
#include "image.h"
#include "color.h"

#include <stdint.h>

/**
 * Crosshatch Ink Filter
 *
 * How it works:
 * 1. Convert each pixel to perceived brightness using Rec. 709 luminance.
 * 2. Start from a warm cream parchment paper color.
 * 3. Layer four directional ink hatch patterns depending on darkness:
 *    - luminance < 0.80: diagonal lines (x + y)
 *    - luminance < 0.60: opposite diagonal lines (x - y)
 *    - luminance < 0.40: tighter horizontal lines
 *    - luminance < 0.22: tighter vertical lines
 * 4. Blend dark sepia-black ink onto the paper wherever a hatch stroke hits.
 */
int apply_crosshatch(const Image *src, Image *dst)
{
    if (!src || !dst || !src->data) {
        return 0;
    }
    if (!image_alloc_like(src, dst)) {
        return 0;
    }

    const int w = src->width;
    const int h = src->height;
    const Color paper = { 246, 241, 228, 255 };
    const Color ink   = {  28,  26,  24, 255 };

    int y;
#ifdef _OPENMP
#pragma omp parallel for schedule(static)
#endif
    for (y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            uint8_t px[4];
            image_get_pixel(src, x, y, px);

            float lum = rgb_luminance(px[0], px[1], px[2]);
            float coverage = 0.0f;

            if (lum < 0.80f && ((x + y) % 6 == 0)) {
                coverage += 0.45f;
            }
            if (lum < 0.60f && (((x - y) % 6 + 6) % 6 == 0)) {
                coverage += 0.45f;
            }
            if (lum < 0.40f && (y % 4 == 0)) {
                coverage += 0.40f;
            }
            if (lum < 0.22f && (x % 4 == 0)) {
                coverage += 0.40f;
            }

            if (coverage > 1.0f) {
                coverage = 1.0f;
            }

            Color out_c = color_lerp(paper, ink, coverage);
            uint8_t out[4] = { out_c.r, out_c.g, out_c.b, px[3] };
            image_set_pixel(dst, x, y, out);
        }
    }

    return 1;
}
