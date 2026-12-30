#include "image.h"
#include "color.h"

#include <math.h>
#include <stdlib.h>

/**
 * Aperture diffraction starburst effect.
 *
 * When bright point light sources pass through a camera aperture with N
 * straight blades, Fraunhofer diffraction produces 2*N (or N for even blade
 * counts) sharp radiating spikes around each highlight.
 *
 * Here we extract bright highlights and convolve them along 6 radial spike
 * directions (3 axes: 0, 60, 120 degrees) with exponential falloff.
 */
int apply_diffraction(const Image *src, Image *dst)
{
    if (!src || !src->data || !dst) return 0;
    if (!image_alloc_like(src, dst)) return 0;

    int w = src->width;
    int h = src->height;
    int ch = src->channels;
    size_t pixels = (size_t)w * (size_t)h;

    float *bright = (float *)calloc(pixels, sizeof(float));
    if (!bright) return 0;

    float threshold = 0.78f;
    int y;
#ifdef _OPENMP
#pragma omp parallel for schedule(static)
#endif
    for (y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            size_t p = (size_t)y * (size_t)w + (size_t)x;
            size_t idx = p * (size_t)ch;
            float lum = rgb_luminance(src->data[idx + 0], src->data[idx + 1], src->data[idx + 2]);
            if (lum > threshold) {
                float e = (lum - threshold) / (1.0f - threshold);
                bright[p] = e * e;
            }
        }
    }

    /* 3 bidirectional spike axes (6-point starburst) */
    const float angles[3] = { 0.0f, 1.04719755f, 2.09439510f };
    float dir_x[3], dir_y[3];
    for (int a = 0; a < 3; a++) {
        dir_x[a] = cosf(angles[a]);
        dir_y[a] = sinf(angles[a]);
    }

    int max_len = (w < h ? w : h) / 14;
    if (max_len < 10) max_len = 10;
    if (max_len > 38) max_len = 38;

#ifdef _OPENMP
#pragma omp parallel for schedule(static)
#endif
    for (y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            float spike = 0.0f;
            for (int a = 0; a < 3; a++) {
                float dx = dir_x[a];
                float dy = dir_y[a];
                for (int step = 2; step <= max_len; step += 2) {
                    float falloff = expf(-(float)step / ((float)max_len * 0.45f));
                    int x1 = (int)lrintf((float)x + dx * (float)step);
                    int y1 = (int)lrintf((float)y + dy * (float)step);
                    if (x1 >= 0 && x1 < w && y1 >= 0 && y1 < h) {
                        spike += bright[(size_t)y1 * (size_t)w + (size_t)x1] * falloff;
                    }
                    int x2 = (int)lrintf((float)x - dx * (float)step);
                    int y2 = (int)lrintf((float)y - dy * (float)step);
                    if (x2 >= 0 && x2 < w && y2 >= 0 && y2 < h) {
                        spike += bright[(size_t)y2 * (size_t)w + (size_t)x2] * falloff;
                    }
                }
            }

            size_t idx = ((size_t)y * (size_t)w + (size_t)x) * (size_t)ch;
            float s = spike * 62.0f;
            dst->data[idx + 0] = to_u8((float)src->data[idx + 0] + s * 1.00f);
            dst->data[idx + 1] = to_u8((float)src->data[idx + 1] + s * 0.96f);
            dst->data[idx + 2] = to_u8((float)src->data[idx + 2] + s * 0.88f);
            dst->data[idx + 3] = src->data[idx + 3];
        }
    }

    free(bright);
    return 1;
}
