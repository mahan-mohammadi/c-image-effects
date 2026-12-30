/**
 * Edge Detect Filter (Sobel Operator)
 *
 * Computes horizontal (Gx) and vertical (Gy) brightness gradients using
 * the classic 3x3 Sobel kernels, then outputs the gradient magnitude:
 *   magnitude = sqrt(Gx^2 + Gy^2)
 */
#include "filters.h"
#include "color.h"
#include <math.h>

int apply_edge_detect(const Image *src, Image *dst)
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

            uint8_t mag = to_u8(sqrtf(gx * gx + gy * gy));
            uint8_t out[4] = { mag, mag, mag, center[3] };
            image_set_pixel(dst, x, y, out);
        }
    }

    return 1;
}
