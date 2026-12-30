/**
 * Sharpen Filter
 *
 * Applies a 3x3 convolution kernel that boosts the center pixel
 * relative to its 4-connected neighbors:
 *    0 -1  0
 *   -1  5 -1
 *    0 -1  0
 */
#include "filters.h"

int apply_sharpen(const Image *src, Image *dst)
{
    if (!image_alloc_like(src, dst))
        return 0;

    static const float kernel[3][3] = {
        {  0.0f, -1.0f,  0.0f },
        { -1.0f,  5.0f, -1.0f },
        {  0.0f, -1.0f,  0.0f }
    };

    int y;
#ifdef _OPENMP
#pragma omp parallel for schedule(static)
#endif
    for (y = 0; y < src->height; ++y) {
        for (int x = 0; x < src->width; ++x) {
            float sum[3] = { 0.0f, 0.0f, 0.0f };
            uint8_t center[4];
            image_get_pixel(src, x, y, center);

            for (int ky = -1; ky <= 1; ++ky) {
                for (int kx = -1; kx <= 1; ++kx) {
                    uint8_t px[4];
                    image_get_pixel(src, x + kx, y + ky, px);
                    float w = kernel[ky + 1][kx + 1];
                    sum[0] += (float)px[0] * w;
                    sum[1] += (float)px[1] * w;
                    sum[2] += (float)px[2] * w;
                }
            }

            uint8_t out[4] = {
                to_u8(sum[0]),
                to_u8(sum[1]),
                to_u8(sum[2]),
                center[3]
            };
            image_set_pixel(dst, x, y, out);
        }
    }

    return 1;
}
