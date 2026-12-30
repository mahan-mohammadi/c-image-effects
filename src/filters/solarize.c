#include "image.h"
#include "color.h"
#include <stddef.h>
#include <stdint.h>

/**
 * Sabattier solarization effect.
 *
 * How it works:
 * Classic darkroom solarization occurs when a photographic print is briefly
 * re-exposed to light during development, causing bright tones to invert while
 * dark tones remain normal. Digitally, we invert any RGB channel value above a
 * chosen threshold (128). This produces surreal metallic edges and high-contrast
 * tone reversals reminiscent of Man Ray's photography.
 */
int apply_solarize(const Image *src, Image *dst)
{
    if (!src || !src->data || !dst) return 0;
    if (!image_alloc_like(src, dst)) return 0;

    const uint8_t threshold = 128;

    int y;
#ifdef _OPENMP
#pragma omp parallel for schedule(static)
#endif
    for (y = 0; y < src->height; ++y) {
        for (int x = 0; x < src->width; ++x) {
            uint8_t px[4];
            image_get_pixel(src, x, y, px);

            uint8_t out_px[4];
            for (int ch = 0; ch < 3; ++ch) {
                if (px[ch] > threshold) {
                    out_px[ch] = (uint8_t)(255 - px[ch]);
                } else {
                    out_px[ch] = px[ch];
                }
            }
            out_px[3] = px[3];

            image_set_pixel(dst, x, y, out_px);
        }
    }

    return 1;
}
