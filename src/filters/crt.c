/**
 * CRT Filter
 *
 * Recreates an old tube monitor look with three classic techniques:
 *   1. Subtle barrel curvature
 *   2. Horizontal scanlines
 *   3. RGB phosphor sub-pixel tinting + corner vignette
 */
#include "filters.h"
#include <math.h>

int apply_crt(const Image *src, Image *dst)
{
    if (!image_alloc_like(src, dst))
        return 0;

    float cx = (float)(src->width - 1) * 0.5f;
    float cy = (float)(src->height - 1) * 0.5f;

    int y;
#ifdef _OPENMP
#pragma omp parallel for schedule(static)
#endif
    for (y = 0; y < src->height; ++y) {
        float scan = (y % 2 == 0) ? 0.72f : 1.0f;
        for (int x = 0; x < src->width; ++x) {
            float nx = ((float)x - cx) / cx;
            float ny = ((float)y - cy) / cy;
            float r2 = nx * nx + ny * ny;

            /* Gentle barrel curve */
            float k = 0.14f;
            float sx = cx + nx * (1.0f + k * r2) * cx;
            float sy = cy + ny * (1.0f + k * r2) * cy;

            uint8_t out[4] = { 0, 0, 0, 255 };
            if (sx >= 0.0f && sx < (float)src->width && sy >= 0.0f && sy < (float)src->height) {
                image_sample_bilinear(src, sx, sy, out);

                /* Subtle RGB shadow mask */
                int triad = x % 3;
                float mr = (triad == 0) ? 1.12f : 0.88f;
                float mg = (triad == 1) ? 1.12f : 0.88f;
                float mb = (triad == 2) ? 1.12f : 0.88f;

                float vig = clamp_float(1.0f - 0.35f * r2, 0.0f, 1.0f);
                out[0] = to_u8((float)out[0] * mr * scan * vig);
                out[1] = to_u8((float)out[1] * mg * scan * vig);
                out[2] = to_u8((float)out[2] * mb * scan * vig);
            }
            image_set_pixel(dst, x, y, out);
        }
    }

    return 1;
}
