#include "image.h"
#include "color.h"

#include <math.h>
#include <stdlib.h>

/**
 * Anamorphic lens flare effect.
 *
 * Anamorphic cinema lenses use cylindrical elements that stretch bright
 * highlights horizontally into signature cyan-blue streaks across the frame.
 *
 * Algorithm:
 * 1. Extract bright pixels above a luminance threshold.
 * 2. Perform a wide horizontal Gaussian-like streak pass on the bright buffer.
 * 3. Add the tinted cyan-blue streak back onto the original image with a
 *    subtle cinematic teal-shadow / warm-highlight grade.
 */
int apply_anamorphic(const Image *src, Image *dst)
{
    if (!src || !src->data || !dst) return 0;
    if (!image_alloc_like(src, dst)) return 0;

    int w = src->width;
    int h = src->height;
    int ch = src->channels;
    size_t pixels = (size_t)w * (size_t)h;

    float *bright = (float *)calloc(pixels, sizeof(float));
    float *streak = (float *)calloc(pixels, sizeof(float));
    if (!bright || !streak) {
        free(bright);
        free(streak);
        return 0;
    }

    float threshold = 0.72f;
#ifdef _OPENMP
#pragma omp parallel for schedule(static)
#endif
    for (int y = 0; y < h; y++) {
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

    /* Wide horizontal exponential streak */
    int radius = w / 10;
    if (radius < 12) radius = 12;
    if (radius > 96) radius = 96;
    float sigma = (float)radius * 0.42f;
    float inv_2s2 = 1.0f / (2.0f * sigma * sigma);

#ifdef _OPENMP
#pragma omp parallel for schedule(static)
#endif
    for (int y = 0; y < h; y++) {
        size_t row = (size_t)y * (size_t)w;
        for (int x = 0; x < w; x++) {
            float acc = 0.0f;
            float wsum = 0.0f;
            int x0 = clamp_int(x - radius, 0, w - 1);
            int x1 = clamp_int(x + radius, 0, w - 1);
            for (int kx = x0; kx <= x1; kx += 2) {
                float d = (float)(kx - x);
                float weight = expf(-(d * d) * inv_2s2);
                acc += bright[row + (size_t)kx] * weight;
                wsum += weight;
            }
            streak[row + (size_t)x] = (wsum > 0.0f) ? (acc / wsum) : 0.0f;
        }
    }

    /* Composite cyan-blue anamorphic streaks */
#ifdef _OPENMP
#pragma omp parallel for schedule(static)
#endif
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            size_t p = (size_t)y * (size_t)w + (size_t)x;
            size_t idx = p * (size_t)ch;
            float s = streak[p] * 255.0f * 1.6f;

            float r = (float)src->data[idx + 0] + s * 0.25f;
            float g = (float)src->data[idx + 1] + s * 0.65f;
            float b = (float)src->data[idx + 2] + s * 1.10f;

            dst->data[idx + 0] = to_u8(r);
            dst->data[idx + 1] = to_u8(g);
            dst->data[idx + 2] = to_u8(b);
            dst->data[idx + 3] = src->data[idx + 3];
        }
    }

    free(bright);
    free(streak);
    return 1;
}
