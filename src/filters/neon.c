/**
 * Neon Filter
 *
 * Detects edges with the Sobel operator and colors them with a glowing
 * cyan-to-magenta gradient over a darkened background.
 */
#include "filters.h"
#include "color.h"
#include <math.h>

int apply_neon(const Image *src, Image *dst)
{
    if (!image_alloc_like(src, dst))
        return 0;

    static const int gx_k[3][3] = {
        { -1, 0, 1 },
        { -2, 0, 2 },
        { -1, 0, 1 }
    };
    static const int gy_k[3][3] = {
        { -1, -2, -1 },
        {  0,  0,  0 },
        {  1,  2,  1 }
    };

    static const Color neon_a = {   0, 240, 255, 255 };  /* electric cyan */
    static const Color neon_b = { 255,  40, 200, 255 };  /* neon magenta */

    int y;
#ifdef _OPENMP
#pragma omp parallel for schedule(static)
#endif
    for (y = 0; y < src->height; ++y) {
        for (int x = 0; x < src->width; ++x) {
            float gx = 0.0f;
            float gy = 0.0f;
            uint8_t center[4];
            image_get_pixel(src, x, y, center);

            for (int ky = -1; ky <= 1; ++ky) {
                for (int kx = -1; kx <= 1; ++kx) {
                    uint8_t px[4];
                    image_get_pixel(src, x + kx, y + ky, px);
                    float lum = rgb_luminance(px[0], px[1], px[2]) * 255.0f;
                    gx += lum * (float)gx_k[ky + 1][kx + 1];
                    gy += lum * (float)gy_k[ky + 1][kx + 1];
                }
            }

            float mag = clamp_float(sqrtf(gx * gx + gy * gy) / 255.0f, 0.0f, 1.0f);
            float t = (float)x / (float)(src->width > 1 ? src->width - 1 : 1);
            Color glow = color_lerp(neon_a, neon_b, t);

            uint8_t out[4] = {
                to_u8((float)center[0] * 0.12f + (float)glow.r * mag * 1.4f),
                to_u8((float)center[1] * 0.12f + (float)glow.g * mag * 1.4f),
                to_u8((float)center[2] * 0.12f + (float)glow.b * mag * 1.4f),
                center[3]
            };
            image_set_pixel(dst, x, y, out);
        }
    }

    return 1;
}
