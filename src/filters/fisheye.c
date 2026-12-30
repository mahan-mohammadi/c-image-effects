/**
 * Fisheye Filter
 *
 * Maps each pixel into normalized polar coordinates around the image center
 * and applies a radial barrel distortion:
 *   r' = r^1.6
 * Bilinear sampling keeps the warped image smooth.
 */
#include "filters.h"
#include <math.h>

int apply_fisheye(const Image *src, Image *dst)
{
    if (!image_alloc_like(src, dst))
        return 0;

    float cx = (float)(src->width - 1) * 0.5f;
    float cy = (float)(src->height - 1) * 0.5f;
    float strength = 1.65f;

    int y;
#ifdef _OPENMP
#pragma omp parallel for schedule(static)
#endif
    for (y = 0; y < src->height; ++y) {
        for (int x = 0; x < src->width; ++x) {
            float nx = ((float)x - cx) / cx;
            float ny = ((float)y - cy) / cy;
            float r = sqrtf(nx * nx + ny * ny);

            uint8_t out[4] = { 0, 0, 0, 255 };
            if (r <= 1.0f) {
                float theta = atan2f(ny, nx);
                float nr = powf(r, strength);
                float sx = cx + nr * cosf(theta) * cx;
                float sy = cy + nr * sinf(theta) * cy;
                image_sample_bilinear(src, sx, sy, out);
            }
            image_set_pixel(dst, x, y, out);
        }
    }

    return 1;
}
