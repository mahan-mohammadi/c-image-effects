/**
 * Vignette Filter
 *
 * Smoothly darkens the edges and corners of an image based on
 * each pixel's normalized distance from the center.
 */
#include "filters.h"
#include <math.h>

int apply_vignette(const Image *src, Image *dst)
{
    if (!image_alloc_like(src, dst))
        return 0;

    float cx = (float)(src->width - 1) * 0.5f;
    float cy = (float)(src->height - 1) * 0.5f;
    float max_dist = sqrtf(cx * cx + cy * cy);

    int y;
#ifdef _OPENMP
#pragma omp parallel for schedule(static)
#endif
    for (y = 0; y < src->height; ++y) {
        for (int x = 0; x < src->width; ++x) {
            float dx = (float)x - cx;
            float dy = (float)y - cy;
            float dist = sqrtf(dx * dx + dy * dy) / max_dist;
            float factor = clamp_float(1.0f - 0.85f * dist * dist, 0.0f, 1.0f);

            size_t idx = pixel_index(src, x, y);
            dst->data[idx + 0] = to_u8((float)src->data[idx + 0] * factor);
            dst->data[idx + 1] = to_u8((float)src->data[idx + 1] * factor);
            dst->data[idx + 2] = to_u8((float)src->data[idx + 2] * factor);
            if (src->channels >= 4)
                dst->data[idx + 3] = src->data[idx + 3];
        }
    }

    return 1;
}
