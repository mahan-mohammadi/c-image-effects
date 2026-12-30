#include "image.h"
#include "color.h"

#include <math.h>
#include <stdint.h>

/*
 * Moire Interference Effect
 * -------------------------
 * Concept: When two periodic wave gratings with slightly different frequencies
 * or angles overlap, they produce a low-frequency beat pattern known as a
 * moire fringe. We compute the interference of two sinusoidal gratings (one
 * radial, one rotated linear) and modulate the image luminance with it.
 */

int apply_moire(const Image *src, Image *dst)
{
    if (!src || !src->data || !dst) return 0;
    if (!image_alloc_like(src, dst)) return 0;

    const int w = src->width;
    const int h = src->height;
    const float cx = (w - 1) * 0.5f;
    const float cy = (h - 1) * 0.5f;

    const float freq_a = 0.24f;
    const float freq_b = 0.27f;
    const float cos_t = 0.9659f; /* cos(15 deg) */
    const float sin_t = 0.2588f; /* sin(15 deg) */

    int y;
#ifdef _OPENMP
#pragma omp parallel for schedule(static)
#endif
    for (y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            float dx = (float)x - cx;
            float dy = (float)y - cy;
            float dist = sqrtf(dx * dx + dy * dy);

            float wave1 = 0.5f + 0.5f * sinf(dist * freq_a);
            float rot_x = dx * cos_t - dy * sin_t;
            float wave2 = 0.5f + 0.5f * sinf(rot_x * freq_b);

            float fringe = wave1 * wave2; /* [0, 1] interference pattern */
            float mod = 0.65f + 0.60f * fringe;

            uint8_t px[4];
            image_get_pixel(src, x, y, px);

            uint8_t out[4];
            out[0] = to_u8((float)px[0] * mod);
            out[1] = to_u8((float)px[1] * (0.70f + 0.50f * fringe));
            out[2] = to_u8((float)px[2] * (0.75f + 0.45f * (1.0f - wave1 * 0.4f)));
            out[3] = px[3];
            image_set_pixel(dst, x, y, out);
        }
    }

    return 1;
}
