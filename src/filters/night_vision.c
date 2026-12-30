#include "image.h"
#include "color.h"

#include <math.h>

/**
 * Night-vision phosphor goggles effect.
 *
 * Image intensifier tubes amplify faint light and project it onto a P43
 * green phosphor screen. We simulate this with:
 * - Luminance gain/compression so dark regions become visible
 * - Green phosphor color mapping
 * - Subtle horizontal CRT scanlines
 * - High-ISO amplification noise
 * - Circular optical tube vignetting
 */
int apply_night_vision(const Image *src, Image *dst)
{
    if (!src || !src->data || !dst) return 0;
    if (!image_alloc_like(src, dst)) return 0;

    int w = src->width;
    int h = src->height;
    int ch = src->channels;
    float cx = (float)(w - 1) * 0.5f;
    float cy = (float)(h - 1) * 0.5f;
    float max_r = (w < h ? (float)w : (float)h) * 0.55f;
    if (max_r < 1.0f) max_r = 1.0f;

    int y;
#ifdef _OPENMP
#pragma omp parallel for schedule(static)
#endif
    for (y = 0; y < h; y++) {
        /* Subtle horizontal scanline modulation */
        float scanline = (y % 2 == 0) ? 1.0f : 0.86f;
        for (int x = 0; x < w; x++) {
            size_t idx = ((size_t)y * (size_t)w + (size_t)x) * (size_t)ch;
            float lum = rgb_luminance(src->data[idx + 0], src->data[idx + 1], src->data[idx + 2]);

            /* Boost darks using gamma < 1.0 */
            float boosted = powf(clamp_float(lum, 0.0f, 1.0f), 0.58f) * 1.12f;

            /* Deterministic high-ISO sensor grain */
            uint32_t hash = (uint32_t)(x * 747796405u + y * 2891336453u);
            hash = ((hash >> ((hash >> 28u) + 4u)) ^ hash) * 277803737u;
            float noise = ((float)(hash & 0xFFu) / 255.0f - 0.5f) * 0.14f;

            /* Circular tube vignette */
            float dx = (float)x - cx;
            float dy = (float)y - cy;
            float r = sqrtf(dx * dx + dy * dy) / max_r;
            float vig = 1.0f - clamp_float((r - 0.55f) / 0.55f, 0.0f, 1.0f);
            vig = vig * vig;

            float v = clamp_float((boosted + noise) * scanline * vig, 0.0f, 1.0f);

            /* P43 phosphor green tint with slight white-out in hot highlights */
            float red   = v * 0.16f + (v > 0.85f ? (v - 0.85f) * 2.5f : 0.0f);
            float green = v * 1.00f;
            float blue  = v * 0.22f + (v > 0.85f ? (v - 0.85f) * 2.2f : 0.0f);

            dst->data[idx + 0] = to_u8(red * 255.0f);
            dst->data[idx + 1] = to_u8(green * 255.0f);
            dst->data[idx + 2] = to_u8(blue * 255.0f);
            dst->data[idx + 3] = src->data[idx + 3];
        }
    }

    return 1;
}
