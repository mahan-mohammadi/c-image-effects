#include "image.h"
#include "color.h"

#include <math.h>
#include <stddef.h>
#include <stdint.h>

/**
 * Deterministic hash returning a value in [-1.0, 1.0] for subtle paper grain.
 */
static float paper_noise(int x, int y)
{
    uint32_t n = (uint32_t)(x * 374761393 + y * 668265263);
    n = (n ^ (n >> 13)) * 1274126177u;
    n = n ^ (n >> 16);
    return ((float)(n & 0xFFFFu) / 32767.5f) - 1.0f;
}

/**
 * Watercolor Effect
 *
 * Combines three visual cues of real watercolor painting:
 * 1. Edge-preserving wash: a bilateral-style weighted average blurs flat
 *    regions into soft pools of color while keeping distinct color boundaries.
 * 2. Pigment pooling: subtle luminance gradient detection darkens the borders
 *    where wet paint dries and concentrates along edges.
 * 3. Paper tooth: a gentle deterministic grain mimics cold-press watercolor
 *    paper absorbing the pigment.
 */
int apply_watercolor(const Image *src, Image *dst)
{
    if (!src || !src->data || !dst) {
        return -1;
    }
    if (image_alloc_like(src, dst) != 0) {
        return -1;
    }

    const int radius = 3;
    const float sigma_color = 32.0f;
    const float inv_2sigma2 = 1.0f / (2.0f * sigma_color * sigma_color);
    const int w = src->width;
    const int h = src->height;

    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            uint8_t center[4];
            image_get_pixel(src, x, y, center);

            float sum_r = 0.0f;
            float sum_g = 0.0f;
            float sum_b = 0.0f;
            float sum_w = 0.0f;

            for (int dy = -radius; dy <= radius; ++dy) {
                int ny = clamp_int(y + dy, 0, h - 1);
                for (int dx = -radius; dx <= radius; ++dx) {
                    int nx = clamp_int(x + dx, 0, w - 1);
                    uint8_t px[4];
                    image_get_pixel(src, nx, ny, px);

                    float dr = (float)px[0] - (float)center[0];
                    float dg = (float)px[1] - (float)center[1];
                    float db = (float)px[2] - (float)center[2];
                    float dist2 = dr * dr + dg * dg + db * db;

                    float weight = expf(-dist2 * inv_2sigma2);
                    sum_r += (float)px[0] * weight;
                    sum_g += (float)px[1] * weight;
                    sum_b += (float)px[2] * weight;
                    sum_w += weight;
                }
            }

            float inv_w = (sum_w > 0.0f) ? (1.0f / sum_w) : 1.0f;
            float r = sum_r * inv_w;
            float g = sum_g * inv_w;
            float b = sum_b * inv_w;

            /* Gentle saturation boost so washes stay vibrant */
            float lum = 0.2126f * r + 0.7152f * g + 0.0722f * b;
            const float sat = 1.18f;
            r = lum + (r - lum) * sat;
            g = lum + (g - lum) * sat;
            b = lum + (b - lum) * sat;

            /* Subtle pigment pooling along luminance edges */
            uint8_t px_l[4], px_r[4], px_u[4], px_d[4];
            image_get_pixel(src, clamp_int(x - 1, 0, w - 1), y, px_l);
            image_get_pixel(src, clamp_int(x + 1, 0, w - 1), y, px_r);
            image_get_pixel(src, x, clamp_int(y - 1, 0, h - 1), px_u);
            image_get_pixel(src, x, clamp_int(y + 1, 0, h - 1), px_d);

            float gx = rgb_luminance(px_r[0], px_r[1], px_r[2])
                     - rgb_luminance(px_l[0], px_l[1], px_l[2]);
            float gy = rgb_luminance(px_d[0], px_d[1], px_d[2])
                     - rgb_luminance(px_u[0], px_u[1], px_u[2]);
            float edge = sqrtf(gx * gx + gy * gy);
            float pool = 1.0f - clamp_float(edge * 0.65f, 0.0f, 0.28f);

            /* Fine paper grain */
            float grain = paper_noise(x, y) * 6.0f;

            uint8_t out[4];
            out[0] = to_u8(r * pool + grain);
            out[1] = to_u8(g * pool + grain);
            out[2] = to_u8(b * pool + grain);
            out[3] = center[3];

            image_set_pixel(dst, x, y, out);
        }
    }

    return 0;
}
