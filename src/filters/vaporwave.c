/**
 * Vaporwave Filter
 *
 * Blends the image toward a nostalgic neon magenta/cyan gradient
 * with subtle horizontal scanlines and boosted contrast.
 */
#include "filters.h"
#include "color.h"

int apply_vaporwave(const Image *src, Image *dst)
{
    if (!image_alloc_like(src, dst))
        return 0;

    static const Color shadow_col = {  48,  10,  96, 255 };  /* deep purple */
    static const Color mid_col    = { 255,  70, 180, 255 };  /* hot pink */
    static const Color high_col   = {  60, 240, 255, 255 };  /* electric cyan */

    int y;
#ifdef _OPENMP
#pragma omp parallel for schedule(static)
#endif
    for (y = 0; y < src->height; ++y) {
        float scan = (y % 4 == 0) ? 0.88f : 1.0f;
        for (int x = 0; x < src->width; ++x) {
            size_t i = pixel_index(src, x, y);
            float lum = rgb_luminance(src->data[i], src->data[i + 1], src->data[i + 2]);

            Color mapped = (lum < 0.5f)
                ? color_lerp(shadow_col, mid_col, lum * 2.0f)
                : color_lerp(mid_col, high_col, (lum - 0.5f) * 2.0f);

            /* Blend 65% palette with 35% original for recognizable detail */
            dst->data[i + 0] = to_u8(((float)src->data[i + 0] * 0.35f + mapped.r * 0.65f) * scan);
            dst->data[i + 1] = to_u8(((float)src->data[i + 1] * 0.35f + mapped.g * 0.65f) * scan);
            dst->data[i + 2] = to_u8(((float)src->data[i + 2] * 0.35f + mapped.b * 0.65f) * scan);
            if (src->channels >= 4)
                dst->data[i + 3] = src->data[i + 3];
        }
    }

    return 1;
}
