#include "filters.h"
#include "color.h"

/**
 * Cross-processing simulates developing slide film (E-6) in color negative
 * (C-41) chemicals. The mismatched dye couplers create exaggerated S-curves,
 * cyan/green shadows, and warm yellow/magenta highlights.
 *
 * Math:
 * - Apply a smoothstep-based S-curve: s(x) = x^2 * (3 - 2x) blended with x.
 * - Red: strong contrast with slightly crushed shadows and lifted highlights.
 * - Green: subtle lift in shadows/midtones for the classic sickly-cool cast.
 * - Blue: boosted in shadows (cyan/teal feel) and suppressed in highlights
 *   (yellow/warm highlights).
 */
static float s_curve(float x, float strength)
{
    x = clamp_float(x, 0.0f, 1.0f);
    const float smooth = x * x * (3.0f - 2.0f * x);
    return x + (smooth - x) * strength;
}

int apply_cross_process(const Image *src, Image *dst)
{
    if (!src || !src->data || !dst) return -1;
    if (image_alloc_like(src, dst) != 0) return -1;

    const int total = src->width * src->height;
    for (int i = 0; i < total; ++i) {
        const size_t idx = (size_t)i * (size_t)src->channels;
        const float r = src->data[idx + 0] / 255.0f;
        const float g = src->data[idx + 1] / 255.0f;
        const float b = src->data[idx + 2] / 255.0f;

        float cr = s_curve(r, 0.85f);
        float cg = s_curve(g, 0.65f);
        float cb = s_curve(b, 0.35f);

        /* Channel shifts: cyan/green shadows, warm yellow highlights */
        cr = cr * 1.08f - 0.04f;
        cg = cg * 1.02f + 0.03f * (1.0f - cg);
        cb = cb * 0.78f + 0.14f;

        dst->data[idx + 0] = to_u8(clamp_float(cr, 0.0f, 1.0f) * 255.0f);
        dst->data[idx + 1] = to_u8(clamp_float(cg, 0.0f, 1.0f) * 255.0f);
        dst->data[idx + 2] = to_u8(clamp_float(cb, 0.0f, 1.0f) * 255.0f);
        dst->data[idx + 3] = src->data[idx + 3];
    }

    return 0;
}
