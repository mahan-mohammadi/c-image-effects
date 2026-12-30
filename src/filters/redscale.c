#include "filters.h"
#include "color.h"

#include <math.h>

/**
 * Redscale simulates loading 35mm color negative film backwards into a camera.
 * Because light enters through the red-sensitive layer first, red is heavily
 * exposed, green is partially attenuated, and blue barely receives any light.
 *
 * Math:
 * - Compute Rec. 709 luminance L in [0, 1].
 * - Shape each channel with a power curve (gamma):
 *     R' = L^0.72          (boosted shadows/midtones, warm highlights)
 *     G' = 0.65 * L^1.35   (compressed midtones -> burnt orange)
 *     B' = 0.22 * L^2.20   (strongly suppressed -> deep crimson shadows)
 * - Blend slightly with the original channels to preserve subtle color cues.
 */
int apply_redscale(const Image *src, Image *dst)
{
    if (!src || !src->data || !dst) return -1;
    if (image_alloc_like(src, dst) != 0) return -1;

    const int total = src->width * src->height;
    for (int i = 0; i < total; ++i) {
        const size_t idx = (size_t)i * (size_t)src->channels;
        const float r = src->data[idx + 0] / 255.0f;
        const float g = src->data[idx + 1] / 255.0f;
        const float b = src->data[idx + 2] / 255.0f;

        const float lum = rgb_luminance(src->data[idx + 0],
                                        src->data[idx + 1],
                                        src->data[idx + 2]);

        const float out_r = clamp_float(powf(lum, 0.72f) * 0.85f + r * 0.25f, 0.0f, 1.0f);
        const float out_g = clamp_float(powf(lum, 1.35f) * 0.58f + g * 0.14f, 0.0f, 1.0f);
        const float out_b = clamp_float(powf(lum, 2.20f) * 0.18f + b * 0.06f, 0.0f, 1.0f);

        dst->data[idx + 0] = to_u8(out_r * 255.0f);
        dst->data[idx + 1] = to_u8(out_g * 255.0f);
        dst->data[idx + 2] = to_u8(out_b * 255.0f);
        dst->data[idx + 3] = src->data[idx + 3];
    }

    return 0;
}
