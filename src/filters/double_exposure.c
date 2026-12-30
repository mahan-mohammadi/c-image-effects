#include "filters.h"
#include "color.h"

/**
 * Double exposure simulates exposing the same frame of film twice without
 * advancing it. Here we composite the original image with a slightly offset,
 * horizontally mirrored copy using screen blending:
 *
 *     screen(a, b) = 1 - (1 - a) * (1 - b)
 *
 * Screen blending mimics how additive light accumulates on film: dark areas
 * reveal the second exposure, while bright areas stay luminous and dreamy.
 */
int apply_double_exposure(const Image *src, Image *dst)
{
    if (!src || !src->data || !dst) return 0;
    if (!image_alloc_like(src, dst)) return 0;

    const int w = src->width;
    const int h = src->height;
    const int shift_x = w / 18;
    const int shift_y = h / 32;
    const float ghost_mix = 0.65f;

    int y;
#ifdef _OPENMP
#pragma omp parallel for schedule(static)
#endif
    for (y = 0; y < h; ++y) {
        const int gy = clamp_int(y - shift_y, 0, h - 1);
        for (int x = 0; x < w; ++x) {
            const int gx = clamp_int((w - 1 - x) + shift_x, 0, w - 1);

            const size_t idx_a = pixel_index(src, x, y);
            const size_t idx_b = pixel_index(src, gx, gy);

            const float ar = src->data[idx_a + 0] / 255.0f;
            const float ag = src->data[idx_a + 1] / 255.0f;
            const float ab = src->data[idx_a + 2] / 255.0f;

            const float br = src->data[idx_b + 0] / 255.0f;
            const float bg = src->data[idx_b + 1] / 255.0f;
            const float bb = src->data[idx_b + 2] / 255.0f;

            /* Screen blend with subtle warm/cool separation between exposures */
            const float sr = 1.0f - (1.0f - ar) * (1.0f - br * 0.92f);
            const float sg = 1.0f - (1.0f - ag) * (1.0f - bg * 0.85f);
            const float sb = 1.0f - (1.0f - ab) * (1.0f - bb * 0.96f);

            const float out_r = ar + (sr - ar) * ghost_mix;
            const float out_g = ag + (sg - ag) * ghost_mix;
            const float out_b = ab + (sb - ab) * ghost_mix;

            dst->data[idx_a + 0] = to_u8(clamp_float(out_r, 0.0f, 1.0f) * 255.0f);
            dst->data[idx_a + 1] = to_u8(clamp_float(out_g, 0.0f, 1.0f) * 255.0f);
            dst->data[idx_a + 2] = to_u8(clamp_float(out_b, 0.0f, 1.0f) * 255.0f);
            dst->data[idx_a + 3] = src->data[idx_a + 3];
        }
    }

    return 1;
}
