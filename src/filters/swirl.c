#include "image.h"
#include <math.h>

/**
 * Swirl (vortex) distortion effect.
 *
 * For each destination pixel within a circular radius around the image center,
 * we compute an inverse rotation angle that is strongest at the center and
 * smoothly falls off to zero at the edge of the swirl radius. We then rotate
 * the sampling coordinate by that angle and sample the source image using
 * bilinear interpolation so curved edges remain smooth.
 */
int apply_swirl(const Image *src, Image *dst)
{
    if (!src || !dst || !src->data) return 0;
    if (!image_alloc_like(src, dst)) return 0;

    float cx = (float)(src->width - 1) * 0.5f;
    float cy = (float)(src->height - 1) * 0.5f;
    int min_dim = (src->width < src->height) ? src->width : src->height;
    float radius = (float)min_dim * 0.45f;
    if (radius < 1.0f) radius = 1.0f;

    /* Peak twist angle at the center (in radians). */
    const float twist = 2.8f;

    int y;
#ifdef _OPENMP
#pragma omp parallel for schedule(static)
#endif
    for (y = 0; y < src->height; y++) {
        for (int x = 0; x < src->width; x++) {
            float dx = (float)x - cx;
            float dy = (float)y - cy;
            float dist = sqrtf(dx * dx + dy * dy);

            float sx = (float)x;
            float sy = (float)y;

            if (dist < radius) {
                /* Quadratic falloff produces a smooth, natural vortex. */
                float percent = (radius - dist) / radius;
                float angle = percent * percent * twist;
                float s = sinf(angle);
                float c = cosf(angle);

                sx = cx + (dx * c - dy * s);
                sy = cy + (dx * s + dy * c);
            }

            uint8_t out[4];
            image_sample_bilinear(src, sx, sy, out);
            image_set_pixel(dst, x, y, out);
        }
    }

    return 1;
}
