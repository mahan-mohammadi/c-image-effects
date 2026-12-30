#include "filters.h"
#include "color.h"

/**
 * Infrared simulates classic Kodak Aerochrome false-color infrared film.
 * Real foliage strongly reflects near-infrared light, causing green leaves
 * to render in vivid crimson/magenta while blue skies drop into deep slate.
 *
 * Math (channel-mixer approximation):
 * - R' = 1.35 * G + 0.15 * R - 0.35 * B   (foliage -> bright crimson/pink)
 * - G' = 0.85 * R + 0.25 * B - 0.10 * G   (warm tones shift toward gold/green)
 * - B' = 0.70 * B + 0.45 * R - 0.25 * G   (skies deepen, subtle magenta tint)
 * followed by a gentle contrast boost around mid-gray.
 */
int apply_infrared(const Image *src, Image *dst)
{
    if (!src || !src->data || !dst) return -1;
    if (image_alloc_like(src, dst) != 0) return -1;

    const int total = src->width * src->height;
    for (int i = 0; i < total; ++i) {
        const size_t idx = (size_t)i * (size_t)src->channels;
        const float r = src->data[idx + 0] / 255.0f;
        const float g = src->data[idx + 1] / 255.0f;
        const float b = src->data[idx + 2] / 255.0f;

        float ir_r = 1.35f * g + 0.15f * r - 0.35f * b;
        float ir_g = 0.85f * r + 0.25f * b - 0.10f * g;
        float ir_b = 0.70f * b + 0.45f * r - 0.25f * g;

        /* Subtle contrast enhancement */
        ir_r = (ir_r - 0.5f) * 1.12f + 0.5f;
        ir_g = (ir_g - 0.5f) * 1.08f + 0.5f;
        ir_b = (ir_b - 0.5f) * 1.10f + 0.5f;

        dst->data[idx + 0] = to_u8(clamp_float(ir_r, 0.0f, 1.0f) * 255.0f);
        dst->data[idx + 1] = to_u8(clamp_float(ir_g, 0.0f, 1.0f) * 255.0f);
        dst->data[idx + 2] = to_u8(clamp_float(ir_b, 0.0f, 1.0f) * 255.0f);
        dst->data[idx + 3] = src->data[idx + 3];
    }

    return 0;
}
