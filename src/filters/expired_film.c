#include "filters.h"
#include "color.h"

#include <stdint.h>

/**
 * Expired film simulates aged silver-halide stock that has suffered from heat,
 * humidity, and cosmic radiation. Key visual traits:
 * - Elevated base fog (lifted black point / milky shadows)
 * - Reduced contrast and desaturated dye layers
 * - Subtle green/cyan shadow cast and warm/magenta highlight shift
 * - Coarse, deterministic film grain weighted toward midtones
 *
 * Uses a fast xorshift32 PRNG so results are completely reproducible across runs.
 */
static uint32_t xorshift32(uint32_t *state)
{
    uint32_t x = *state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *state = x;
    return x;
}

int apply_expired_film(const Image *src, Image *dst)
{
    if (!src || !src->data || !dst) return -1;
    if (image_alloc_like(src, dst) != 0) return -1;

    uint32_t rng = 0x5EED1979u;
    const int total = src->width * src->height;

    for (int i = 0; i < total; ++i) {
        const size_t idx = (size_t)i * (size_t)src->channels;
        float r = src->data[idx + 0] / 255.0f;
        float g = src->data[idx + 1] / 255.0f;
        float b = src->data[idx + 2] / 255.0f;

        const float lum = rgb_luminance(src->data[idx + 0],
                                        src->data[idx + 1],
                                        src->data[idx + 2]);

        /* Desaturate slightly to mimic dye fade */
        r = r * 0.78f + lum * 0.22f;
        g = g * 0.78f + lum * 0.22f;
        b = b * 0.78f + lum * 0.22f;

        /* Lift black point (base fog) and compress contrast around mid-gray */
        r = (r - 0.5f) * 0.80f + 0.54f;
        g = (g - 0.5f) * 0.78f + 0.52f;
        b = (b - 0.5f) * 0.74f + 0.49f;

        /* Color shift: greenish-cyan shadows, slightly warm/magenta highlights */
        const float shadow = 1.0f - lum;
        const float highlight = lum;
        r += highlight * 0.05f - shadow * 0.03f;
        g += shadow * 0.04f;
        b += shadow * 0.03f + highlight * 0.02f;

        /* Luminance-weighted film grain in [-0.5, 0.5] */
        const float n = ((float)(xorshift32(&rng) & 0xFFFFu) / 65535.0f) - 0.5f;
        const float grain_weight = 0.085f * (0.4f + 0.6f * (1.0f - (2.0f * lum - 1.0f) * (2.0f * lum - 1.0f)));
        const float grain = n * grain_weight;

        dst->data[idx + 0] = to_u8(clamp_float(r + grain, 0.0f, 1.0f) * 255.0f);
        dst->data[idx + 1] = to_u8(clamp_float(g + grain * 0.95f, 0.0f, 1.0f) * 255.0f);
        dst->data[idx + 2] = to_u8(clamp_float(b + grain * 1.05f, 0.0f, 1.0f) * 255.0f);
        dst->data[idx + 3] = src->data[idx + 3];
    }

    return 0;
}
