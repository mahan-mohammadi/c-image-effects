/**
 * VHS Filter
 *
 * Simulates analog videotape playback:
 *   - Horizontal chromatic aberration (red shifted right, blue shifted left)
 *   - Tracking jitter wave on rows
 *   - Scanlines and slight color fade
 */
#include "filters.h"
#include <math.h>

int apply_vhs(const Image *src, Image *dst)
{
    if (!image_alloc_like(src, dst))
        return 0;

    int y;
#ifdef _OPENMP
#pragma omp parallel for schedule(static)
#endif
    for (y = 0; y < src->height; ++y) {
        float jitter = sinf((float)y * 0.12f) * 2.5f;
        /* Occasional stronger tracking bar */
        if ((y % 90) > 84)
            jitter += 10.0f;

        float scan = (y % 3 == 0) ? 0.85f : 1.0f;

        for (int x = 0; x < src->width; ++x) {
            uint8_t pr[4], pg[4], pb[4];
            image_sample_bilinear(src, (float)x + jitter + 4.0f, (float)y, pr);
            image_sample_bilinear(src, (float)x + jitter,        (float)y, pg);
            image_sample_bilinear(src, (float)x + jitter - 4.0f, (float)y, pb);

            /* Slight analog noise hash */
            float noise = (float)(((x * 374761393u + y * 668265263u) >> 16) & 15) - 7.5f;

            uint8_t out[4] = {
                to_u8(((float)pr[0] * 0.92f + 12.0f + noise) * scan),
                to_u8(((float)pg[1] * 0.92f + 12.0f + noise) * scan),
                to_u8(((float)pb[2] * 0.92f + 12.0f + noise) * scan),
                pg[3]
            };
            image_set_pixel(dst, x, y, out);
        }
    }

    return 1;
}
