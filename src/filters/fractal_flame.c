#include "filters.h"
#include "color.h"

#include <math.h>
#include <stdint.h>
#include <stdlib.h>

/*
 * Fractal Flame-Inspired Distortion & Log-Density Mapping
 *
 * Concept:
 *   Fractal flames (Scott Draves, 1992) transform 2D coordinates through
 *   nonlinear "variation" functions (swirl, sinusoidal, spherical, horseshoe)
 *   and apply logarithmic tone mapping to reveal luminous filament structure.
 *
 * Math:
 *   Given normalized centered coordinates (u, v) and radius r = sqrt(u^2+v^2):
 *     - Swirl variation:      (u sin(r^2) - v cos(r^2), u cos(r^2) + v sin(r^2))
 *     - Sinusoidal variation: (sin(u), sin(v))
 *     - Spherical variation:  (u / (r^2 + eps), v / (r^2 + eps))
 *   We blend these variations with the original coordinates and sample the
 *   source image, then apply log-density brightness enhancement.
 */

int apply_fractal_flame(const Image *src, Image *dst)
{
    if (!src || !src->data || !dst) return -1;
    if (image_alloc_like(src, dst) != 0) return -1;

    const int w = src->width;
    const int h = src->height;
    const float cx = 0.5f * (float)(w - 1);
    const float cy = 0.5f * (float)(h - 1);
    const float scale = 0.5f * (float)(w < h ? w : h);
    const float inv_scale = (scale > 0.0f) ? (1.0f / scale) : 1.0f;

    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            float u = ((float)x - cx) * inv_scale;
            float v = ((float)y - cy) * inv_scale;
            float r2 = u * u + v * v;
            float r = sqrtf(r2);

            /* Variation 1: Swirl */
            float sr = sinf(r2 * 1.4f);
            float cr = cosf(r2 * 1.4f);
            float sw_x = u * sr - v * cr;
            float sw_y = u * cr + v * sr;

            /* Variation 2: Sinusoidal */
            float si_x = sinf(u * 2.2f);
            float si_y = sinf(v * 2.2f);

            /* Variation 3: Horseshoe */
            float inv_r = 1.0f / (r + 0.35f);
            float hs_x = (u - v) * (u + v) * inv_r;
            float hs_y = 2.0f * u * v * inv_r;

            /* Blend variations for two layered flame samples. */
            float fx1 = cx + (0.50f * u + 0.30f * sw_x + 0.20f * si_x) * scale;
            float fy1 = cy + (0.50f * v + 0.30f * sw_y + 0.20f * si_y) * scale;

            float fx2 = cx + (0.35f * u + 0.35f * hs_x + 0.30f * si_x) * scale;
            float fy2 = cy + (0.35f * v + 0.35f * hs_y + 0.30f * si_y) * scale;

            uint8_t c1[4], c2[4], base[4];
            image_sample_bilinear(src, fx1, fy1, c1);
            image_sample_bilinear(src, fx2, fy2, c2);
            image_get_pixel(src, x, y, base);

            /* Log-density style tone boost for glowing flame filaments. */
            float r_mix = (0.45f * base[0] + 0.35f * c1[0] + 0.20f * c2[0]) / 255.0f;
            float g_mix = (0.45f * base[1] + 0.35f * c1[1] + 0.20f * c2[1]) / 255.0f;
            float b_mix = (0.45f * base[2] + 0.35f * c1[2] + 0.20f * c2[2]) / 255.0f;

            float lum = 0.2126f * r_mix + 0.7152f * g_mix + 0.0722f * b_mix;
            float log_gain = logf(1.0f + lum * 6.0f) / logf(7.0f);
            float mult = (lum > 1e-4f) ? (log_gain / lum) : 1.0f;

            float out_r = (r_mix * mult) * 255.0f;
            float out_g = (g_mix * mult) * 255.0f;
            float out_b = (b_mix * mult) * 255.0f;

            /* Subtle warm/violet flame edge glow near outer radius. */
            float glow = clamp_float(r * 0.22f, 0.0f, 0.35f);
            out_r += glow * 90.0f;
            out_g += glow * 25.0f;
            out_b += glow * 110.0f;

            uint8_t out[4] = {to_u8(out_r), to_u8(out_g), to_u8(out_b), base[3]};
            image_set_pixel(dst, x, y, out);
        }
    }

    return 0;
}
