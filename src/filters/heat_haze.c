/**
 * Heat Haze Filter
 *
 * Simulates rising hot air shimmer by displacing each pixel's sample
 * coordinates with gentle sine waves that vary across x and y.
 */
#include "filters.h"
#include <math.h>

int apply_heat_haze(const Image *src, Image *dst)
{
    if (!image_alloc_like(src, dst))
        return 0;

    int y;
#ifdef _OPENMP
#pragma omp parallel for schedule(static)
#endif
    for (y = 0; y < src->height; ++y) {
        for (int x = 0; x < src->width; ++x) {
            float dx = sinf((float)y * 0.08f + (float)x * 0.02f) * 5.0f;
            float dy = cosf((float)x * 0.06f + (float)y * 0.03f) * 3.0f;

            uint8_t out[4];
            image_sample_bilinear(src, (float)x + dx, (float)y + dy, out);
            image_set_pixel(dst, x, y, out);
        }
    }

    return 1;
}
