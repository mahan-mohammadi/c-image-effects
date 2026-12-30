#include "filters.h"
#include "color.h"

#include <math.h>

/**
 * Light leaks simulate stray ambient light slipping through worn foam seals
 * on an analog camera body and fogging the edges of the film frame.
 *
 * Math:
 * - Normalize pixel coordinates (u, v) to [0, 1].
 * - Construct three smooth analytical leak envelopes:
 *     1. Left-edge warm amber-red band (Gaussian in u, gentle wave in v).
 *     2. Top-right corner soft orange-yellow flare (radial falloff).
 *     3. Bottom-left subtle magenta fog.
 * - Screen-blend the combined leak color onto the source image so bright
 *   areas stay natural instead of clipping harshly.
 */
int apply_light_leaks(const Image *src, Image *dst)
{
    if (!src || !src->data || !dst) return 0;
    if (!image_alloc_like(src, dst)) return 0;

    const int w = src->width;
    const int h = src->height;
    const float inv_w = (w > 1) ? 1.0f / (float)(w - 1) : 0.0f;
    const float inv_h = (h > 1) ? 1.0f / (float)(h - 1) : 0.0f;

    int y;
#ifdef _OPENMP
#pragma omp parallel for schedule(static)
#endif
    for (y = 0; y < h; ++y) {
        const float v = (float)y * inv_h;
        for (int x = 0; x < w; ++x) {
            const float u = (float)x * inv_w;

            /* 1. Left-edge warm red-orange leak */
            const float d1 = u / 0.24f;
            const float wave = 0.75f + 0.25f * sinf(v * 3.14159265f * 1.4f + 0.4f);
            const float leak1 = expf(-d1 * d1) * wave * 0.72f;

            /* 2. Top-right corner golden-orange flare */
            const float dx2 = (u - 1.02f) / 0.38f;
            const float dy2 = (v + 0.04f) / 0.48f;
            const float leak2 = expf(-(dx2 * dx2 + dy2 * dy2)) * 0.60f;

            /* 3. Bottom-left subtle magenta edge fog */
            const float dx3 = u / 0.30f;
            const float dy3 = (v - 1.05f) / 0.40f;
            const float leak3 = expf(-(dx3 * dx3 + dy3 * dy3)) * 0.32f;

            const float lr = clamp_float(leak1 * 1.00f + leak2 * 1.00f + leak3 * 0.75f, 0.0f, 1.0f);
            const float lg = clamp_float(leak1 * 0.28f + leak2 * 0.58f + leak3 * 0.12f, 0.0f, 1.0f);
            const float lb = clamp_float(leak1 * 0.05f + leak2 * 0.10f + leak3 * 0.55f, 0.0f, 1.0f);

            const size_t idx = pixel_index(src, x, y);
            const float sr = src->data[idx + 0] / 255.0f;
            const float sg = src->data[idx + 1] / 255.0f;
            const float sb = src->data[idx + 2] / 255.0f;

            /* Screen blend: 1 - (1 - src) * (1 - leak) */
            const float out_r = 1.0f - (1.0f - sr) * (1.0f - lr);
            const float out_g = 1.0f - (1.0f - sg) * (1.0f - lg);
            const float out_b = 1.0f - (1.0f - sb) * (1.0f - lb);

            dst->data[idx + 0] = to_u8(out_r * 255.0f);
            dst->data[idx + 1] = to_u8(out_g * 255.0f);
            dst->data[idx + 2] = to_u8(out_b * 255.0f);
            dst->data[idx + 3] = src->data[idx + 3];
        }
    }

    return 1;
}
