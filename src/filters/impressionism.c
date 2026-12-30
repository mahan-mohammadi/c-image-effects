#include "image.h"
#include "color.h"

#include <math.h>
#include <stddef.h>
#include <stdint.h>

/**
 * Deterministic hash returning a float in [0.0, 1.0].
 */
static float hash01(int x, int y, uint32_t seed)
{
    uint32_t n = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u + seed * 2147483647u;
    n = (n ^ (n >> 13)) * 1274126177u;
    n = n ^ (n >> 16);
    return (float)(n & 0xFFFFu) / 65535.0f;
}

/**
 * Impressionism Effect
 *
 * Approximates short, broken, directional brushstrokes characteristic of
 * Impressionist painting. We start from a soft copy of the source image so no
 * background gaps show through, then stamp jittered elliptical paint dabs
 * across the canvas. Each dab aligns roughly perpendicular to the local
 * luminance gradient (or follows a gentle swirling angle in flat areas), with
 * slight per-stroke color variation blended using `color_lerp`.
 */
int apply_impressionism(const Image *src, Image *dst)
{
    if (!src || !src->data || !dst) {
        return -1;
    }
    if (image_alloc_like(src, dst) != 0) {
        return -1;
    }

    const int w = src->width;
    const int h = src->height;

    /* Base layer: copy source image so the canvas starts fully covered */
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            uint8_t px[4];
            image_get_pixel(src, x, y, px);
            image_set_pixel(dst, x, y, px);
        }
    }

    const int step = 4;
    const float rx = 4.5f; /* half-length of brush dab */
    const float ry = 2.0f; /* half-width of brush dab */

    for (int gy = 0; gy < h; gy += step) {
        for (int gx = 0; gx < w; gx += step) {
            int cx = clamp_int(gx + (int)((hash01(gx, gy, 1u) - 0.5f) * (float)step * 1.5f), 0, w - 1);
            int cy = clamp_int(gy + (int)((hash01(gx, gy, 2u) - 0.5f) * (float)step * 1.5f), 0, h - 1);

            uint8_t base_px[4];
            image_get_pixel(src, cx, cy, base_px);

            /* Slight painterly color jitter */
            float shift = (hash01(gx, gy, 3u) - 0.5f) * 26.0f;
            float warm = (hash01(gx, gy, 4u) - 0.5f) * 14.0f;
            Color dab;
            dab.r = to_u8((float)base_px[0] + shift + warm);
            dab.g = to_u8((float)base_px[1] + shift);
            dab.b = to_u8((float)base_px[2] + shift - warm * 0.5f);
            dab.a = base_px[3];

            /* Orient stroke perpendicular to local luminance gradient */
            uint8_t px_l[4], px_r[4], px_u[4], px_d[4];
            image_get_pixel(src, clamp_int(cx - 1, 0, w - 1), cy, px_l);
            image_get_pixel(src, clamp_int(cx + 1, 0, w - 1), cy, px_r);
            image_get_pixel(src, cx, clamp_int(cy - 1, 0, h - 1), px_u);
            image_get_pixel(src, cx, clamp_int(cy + 1, 0, h - 1), px_d);

            float dx_lum = rgb_luminance(px_r[0], px_r[1], px_r[2])
                         - rgb_luminance(px_l[0], px_l[1], px_l[2]);
            float dy_lum = rgb_luminance(px_d[0], px_d[1], px_d[2])
                         - rgb_luminance(px_u[0], px_u[1], px_u[2]);

            float angle;
            if (fabsf(dx_lum) + fabsf(dy_lum) > 0.04f) {
                angle = atan2f(dy_lum, dx_lum) + 1.5707963f;
            } else {
                angle = (hash01(gx, gy, 5u) - 0.5f) * 1.4f + 0.55f;
            }

            float cos_a = cosf(angle);
            float sin_a = sinf(angle);

            int bound = (int)ceilf(rx) + 1;
            for (int oy = -bound; oy <= bound; ++oy) {
                int py = cy + oy;
                if (py < 0 || py >= h) continue;
                for (int ox = -bound; ox <= bound; ++ox) {
                    int px = cx + ox;
                    if (px < 0 || px >= w) continue;

                    float u = (float)ox * cos_a + (float)oy * sin_a;
                    float v = -(float)ox * sin_a + (float)oy * cos_a;
                    float ell = (u * u) / (rx * rx) + (v * v) / (ry * ry);

                    if (ell <= 1.0f) {
                        uint8_t cur_px[4];
                        image_get_pixel(dst, px, py, cur_px);
                        Color cur = {cur_px[0], cur_px[1], cur_px[2], cur_px[3]};

                        /* Soft feathered edge for each brush dab */
                        float alpha = clamp_float((1.0f - ell) * 1.25f, 0.0f, 0.85f);
                        Color blended = color_lerp(cur, dab, alpha);

                        uint8_t out[4] = {blended.r, blended.g, blended.b, cur_px[3]};
                        image_set_pixel(dst, px, py, out);
                    }
                }
            }
        }
    }

    return 0;
}
