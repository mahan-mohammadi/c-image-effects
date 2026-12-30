#include "filters.h"
#include "color.h"

#include <math.h>
#include <stdint.h>
#include <stdlib.h>

/*
 * Topographic Contour Field (Isolines)
 *
 * Concept:
 *   Treat image brightness as an elevation map z = luminance(x, y) and draw
 *   equally spaced topographic contour lines (isolines) where z crosses
 *   multiples of 1 / N.
 *
 * Math:
 *   For N contour levels, compute the fractional level phase:
 *     phase = frac(z * N)
 *   Pixels where phase is close to 0 or 1 lie on a contour line.
 *   We smooth the line anti-aliasing using a triangular distance to the
 *   nearest integer level.
 */

int apply_contour_field(const Image *src, Image *dst)
{
    if (!src || !src->data || !dst) return 0;
    if (!image_alloc_like(src, dst)) return 0;

    const int w = src->width;
    const int h = src->height;
    const float levels = 12.0f;

    int y;
#ifdef _OPENMP
#pragma omp parallel for schedule(static)
#endif
    for (y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            /* Light 3x3 box smoothing so contour lines are clean, not noisy. */
            float lum_sum = 0.0f;
            float r_sum = 0.0f, g_sum = 0.0f, b_sum = 0.0f;
            int cnt = 0;

            for (int oy = -1; oy <= 1; oy++) {
                int ny = clamp_int(y + oy, 0, h - 1);
                for (int ox = -1; ox <= 1; ox++) {
                    int nx = clamp_int(x + ox, 0, w - 1);
                    uint8_t px[4];
                    image_get_pixel(src, nx, ny, px);
                    lum_sum += rgb_luminance(px[0], px[1], px[2]);
                    r_sum += px[0];
                    g_sum += px[1];
                    b_sum += px[2];
                    cnt++;
                }
            }

            float lum = lum_sum / (float)cnt;
            float scaled = lum * levels;
            float frac = scaled - floorf(scaled);
            /* Distance to nearest integer isoline in [0, 0.5]. */
            float dist = (frac < 0.5f) ? frac : (1.0f - frac);
            float line = 1.0f - clamp_float(dist / 0.09f, 0.0f, 1.0f);

            /* Quantize base tint slightly to mimic topographic map bands. */
            float band = floorf(scaled) / levels;
            float tint = 0.35f + 0.65f * band;
            float br = (r_sum / (float)cnt) * tint;
            float bg = (g_sum / (float)cnt) * tint;
            float bb = (b_sum / (float)cnt) * tint;

            /* Blend dark ink contour lines over the tinted elevation bands. */
            float out_r = br * (1.0f - line) + 18.0f * line;
            float out_g = bg * (1.0f - line) + 24.0f * line;
            float out_b = bb * (1.0f - line) + 32.0f * line;

            uint8_t orig[4];
            image_get_pixel(src, x, y, orig);
            uint8_t out[4] = {to_u8(out_r), to_u8(out_g), to_u8(out_b), orig[3]};
            image_set_pixel(dst, x, y, out);
        }
    }

    return 1;
}
