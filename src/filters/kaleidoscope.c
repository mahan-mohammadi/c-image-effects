/**
 * Kaleidoscope Filter
 *
 * Converts pixel coordinates to polar coordinates (r, angle),
 * folds the angle into a single wedge (segment) with mirroring,
 * and samples the source image symmetrically around the center.
 */
#include "filters.h"
#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

int apply_kaleidoscope(const Image *src, Image *dst)
{
    if (!image_alloc_like(src, dst))
        return 0;

    const int segments = 8;
    const float segment_angle = (float)(2.0 * M_PI / segments);
    float cx = (float)(src->width - 1) * 0.5f;
    float cy = (float)(src->height - 1) * 0.5f;

    int y;
#ifdef _OPENMP
#pragma omp parallel for schedule(static)
#endif
    for (y = 0; y < src->height; ++y) {
        for (int x = 0; x < src->width; ++x) {
            float dx = (float)x - cx;
            float dy = (float)y - cy;
            float r = sqrtf(dx * dx + dy * dy);
            float theta = atan2f(dy, dx);
            if (theta < 0.0f)
                theta += (float)(2.0 * M_PI);

            /* Fold theta into [0, segment_angle] and mirror alternate wedges */
            float a = fmodf(theta, segment_angle);
            if (a > segment_angle * 0.5f)
                a = segment_angle - a;

            float sx = cx + r * cosf(a);
            float sy = cy + r * sinf(a);

            uint8_t out[4];
            image_sample_bilinear(src, sx, sy, out);
            image_set_pixel(dst, x, y, out);
        }
    }

    return 1;
}
