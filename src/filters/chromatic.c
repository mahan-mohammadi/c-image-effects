#include "image.h"
#include <math.h>

/**
 * Chromatic aberration effect.
 *
 * Real camera lenses refract different wavelengths (red, green, blue) by
 * slightly different amounts, especially near the edges of the frame. We
 * simulate this artistic "color fringing" effect by sampling the red channel
 * slightly shifted outward from the image center, keeping green centered, and
 * sampling the blue channel slightly shifted inward.
 */
int apply_chromatic(const Image *src, Image *dst)
{
    if (!src || !dst || !src->data) return 0;
    if (!image_alloc_like(src, dst)) return 0;

    float cx = (float)(src->width - 1) * 0.5f;
    float cy = (float)(src->height - 1) * 0.5f;
    float max_dist = sqrtf(cx * cx + cy * cy);
    if (max_dist < 1.0f) max_dist = 1.0f;

    /* Scale the maximum channel shift with image size for consistent look. */
    float max_shift = fmaxf(3.0f, (float)(src->width < src->height ? src->width : src->height) * 0.012f);

    int y;
#ifdef _OPENMP
#pragma omp parallel for schedule(static)
#endif
    for (y = 0; y < src->height; y++) {
        for (int x = 0; x < src->width; x++) {
            float dx = (float)x - cx;
            float dy = (float)y - cy;
            float dist = sqrtf(dx * dx + dy * dy);
            float t = dist / max_dist;

            /* Unit vector pointing away from the center (0 at the exact center). */
            float nx = (dist > 0.0f) ? (dx / dist) : 0.0f;
            float ny = (dist > 0.0f) ? (dy / dist) : 0.0f;

            /* Stronger aberration toward the corners of the image. */
            float shift = max_shift * t;

            uint8_t px_r[4];
            uint8_t px_g[4];
            uint8_t px_b[4];

            image_sample_bilinear(src, (float)x + nx * shift, (float)y + ny * shift, px_r);
            image_get_pixel(src, x, y, px_g);
            image_sample_bilinear(src, (float)x - nx * shift, (float)y - ny * shift, px_b);

            uint8_t out[4] = { px_r[0], px_g[1], px_b[2], px_g[3] };
            image_set_pixel(dst, x, y, out);
        }
    }

    return 1;
}
