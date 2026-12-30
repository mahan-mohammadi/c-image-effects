#include "image.h"
#include "color.h"

#include <math.h>
#include <stdint.h>

/*
 * Chromatic Dispersion Effect
 * ---------------------------
 * Concept: Models wavelength-dependent refraction (like a prism or cheap lens)
 * where different wavelengths bend by different amounts. Here we sample the
 * image at 6 spectral offsets radially outward from the center and weight each
 * sample by a rainbow spectral curve, producing smooth prismatic fringing.
 */

int apply_chromatic_dispersion(const Image *src, Image *dst)
{
    if (!src || !src->data || !dst) return 0;
    if (!image_alloc_like(src, dst)) return 0;

    const int w = src->width;
    const int h = src->height;
    const float cx = (w - 1) * 0.5f;
    const float cy = (h - 1) * 0.5f;
    const float max_r = sqrtf(cx * cx + cy * cy) + 1e-6f;
    const float strength = 18.0f; /* max radial dispersion in pixels */

    /* Spectral weights for 6 samples from violet to red */
    static const float spec_w[6][3] = {
        { 0.35f, 0.00f, 0.65f },
        { 0.00f, 0.25f, 0.85f },
        { 0.00f, 0.70f, 0.45f },
        { 0.45f, 0.80f, 0.00f },
        { 0.90f, 0.45f, 0.00f },
        { 0.85f, 0.05f, 0.00f }
    };

    float sum_w[3] = { 0.0f, 0.0f, 0.0f };
    for (int i = 0; i < 6; ++i) {
        sum_w[0] += spec_w[i][0];
        sum_w[1] += spec_w[i][1];
        sum_w[2] += spec_w[i][2];
    }

    int y;
#ifdef _OPENMP
#pragma omp parallel for schedule(static)
#endif
    for (y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            float dx = (float)x - cx;
            float dy = (float)y - cy;
            float dist = sqrtf(dx * dx + dy * dy);
            float norm_r = dist / max_r;
            float dir_x = (dist > 1e-5f) ? (dx / dist) : 0.0f;
            float dir_y = (dist > 1e-5f) ? (dy / dist) : 0.0f;

            /* Quadratic falloff so center stays sharp and edges disperse strongly */
            float spread = strength * norm_r * norm_r;

            float acc_r = 0.0f;
            float acc_g = 0.0f;
            float acc_b = 0.0f;

            for (int i = 0; i < 6; ++i) {
                float t = ((float)i / 5.0f) * 2.0f - 1.0f; /* [-1, +1] */
                float sx = (float)x + dir_x * spread * t;
                float sy = (float)y + dir_y * spread * t;

                uint8_t px[4];
                image_sample_bilinear(src, sx, sy, px);

                acc_r += (float)px[0] * spec_w[i][0];
                acc_g += (float)px[1] * spec_w[i][1];
                acc_b += (float)px[2] * spec_w[i][2];
            }

            uint8_t base[4];
            image_get_pixel(src, x, y, base);

            uint8_t out[4];
            out[0] = to_u8(acc_r / sum_w[0]);
            out[1] = to_u8(acc_g / sum_w[1]);
            out[2] = to_u8(acc_b / sum_w[2]);
            out[3] = base[3];
            image_set_pixel(dst, x, y, out);
        }
    }

    return 1;
}
