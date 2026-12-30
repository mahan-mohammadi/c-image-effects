#include "image.h"
#include "color.h"

#include <stddef.h>
#include <stdint.h>

/**
 * Oil Paint Effect
 *
 * Uses a classic intensity-histogram algorithm. For each pixel, we inspect a
 * square neighborhood of radius `RADIUS` and sort every neighbor into one of
 * `LEVELS` brightness bins. The bin with the highest count represents the
 * dominant tone in the local brush region; outputting the average color of
 * that winning bin flattens fine noise into smooth, painterly strokes while
 * preserving strong boundaries between light and dark regions.
 */
int apply_oil_paint(const Image *src, Image *dst)
{
    if (!src || !src->data || !dst) {
        return 0;
    }
    if (!image_alloc_like(src, dst)) {
        return 0;
    }

    const int radius = 3;
    const int levels = 20;
    const int w = src->width;
    const int h = src->height;

    int y;
#ifdef _OPENMP
#pragma omp parallel for schedule(static)
#endif
    for (y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            int count[20] = {0};
            float sum_r[20] = {0.0f};
            float sum_g[20] = {0.0f};
            float sum_b[20] = {0.0f};

            for (int dy = -radius; dy <= radius; ++dy) {
                int ny = clamp_int(y + dy, 0, h - 1);
                for (int dx = -radius; dx <= radius; ++dx) {
                    int nx = clamp_int(x + dx, 0, w - 1);
                    uint8_t px[4];
                    image_get_pixel(src, nx, ny, px);

                    float lum = rgb_luminance(px[0], px[1], px[2]);
                    int bin = (int)(lum * (float)(levels - 1) + 0.5f);
                    bin = clamp_int(bin, 0, levels - 1);

                    count[bin]++;
                    sum_r[bin] += (float)px[0];
                    sum_g[bin] += (float)px[1];
                    sum_b[bin] += (float)px[2];
                }
            }

            int best_bin = 0;
            int max_count = 0;
            for (int i = 0; i < levels; ++i) {
                if (count[i] > max_count) {
                    max_count = count[i];
                    best_bin = i;
                }
            }

            uint8_t src_px[4];
            image_get_pixel(src, x, y, src_px);

            uint8_t out[4];
            if (max_count > 0) {
                float inv = 1.0f / (float)max_count;
                out[0] = to_u8(sum_r[best_bin] * inv);
                out[1] = to_u8(sum_g[best_bin] * inv);
                out[2] = to_u8(sum_b[best_bin] * inv);
            } else {
                out[0] = src_px[0];
                out[1] = src_px[1];
                out[2] = src_px[2];
            }
            out[3] = src_px[3];

            image_set_pixel(dst, x, y, out);
        }
    }

    return 1;
}
