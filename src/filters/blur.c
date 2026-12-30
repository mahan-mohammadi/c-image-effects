/**
 * Blur Filter (Separable Box Blur)
 *
 * Uses a two-pass separable blur (horizontal then vertical) with radius 4.
 * Separable blur produces the same result as a 2D box blur in O(r) per pixel
 * instead of O(r^2), making it much faster and a great optimization lesson.
 */
#include "filters.h"
#include <stdlib.h>

int apply_blur(const Image *src, Image *dst)
{
    if (!image_alloc_like(src, dst))
        return 0;

    Image *tmp = image_create(src->width, src->height, src->channels);
    if (!tmp) {
        free(dst->data);
        dst->data = NULL;
        return 0;
    }

    const int radius = 4;
    const float inv_count = 1.0f / (float)(radius * 2 + 1);

    /* Pass 1: Horizontal */
    int y;
#ifdef _OPENMP
#pragma omp parallel for schedule(static)
#endif
    for (y = 0; y < src->height; ++y) {
        for (int x = 0; x < src->width; ++x) {
            float sum[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
            for (int k = -radius; k <= radius; ++k) {
                uint8_t px[4];
                image_get_pixel(src, x + k, y, px);
                for (int c = 0; c < 4; ++c)
                    sum[c] += (float)px[c];
            }
            uint8_t out[4];
            for (int c = 0; c < 4; ++c)
                out[c] = to_u8(sum[c] * inv_count);
            image_set_pixel(tmp, x, y, out);
        }
    }

    /* Pass 2: Vertical */
#ifdef _OPENMP
#pragma omp parallel for schedule(static)
#endif
    for (y = 0; y < src->height; ++y) {
        for (int x = 0; x < src->width; ++x) {
            float sum[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
            for (int k = -radius; k <= radius; ++k) {
                uint8_t px[4];
                image_get_pixel(tmp, x, y + k, px);
                for (int c = 0; c < 4; ++c)
                    sum[c] += (float)px[c];
            }
            uint8_t out[4];
            for (int c = 0; c < 4; ++c)
                out[c] = to_u8(sum[c] * inv_count);
            image_set_pixel(dst, x, y, out);
        }
    }

    image_free(tmp);
    return 1;
}
