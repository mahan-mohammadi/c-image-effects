#include "image.h"
#include "color.h"

#include <math.h>
#include <stdlib.h>

/**
 * Tilt-shift miniature effect.
 *
 * A real tilt-shift lens tilts the plane of focus so that only a narrow
 * horizontal band of the scene is sharp while everything above and below
 * falls smoothly into blur. Combined with a modest saturation boost, this
 * tricks the visual cortex into interpreting life-sized scenes as tiny models.
 *
 * For efficiency, we compute a single separable box blur approximation of the
 * out-of-focus layer (two passes for a smoother triangular/Gaussian-like
 * kernel) and blend it with the sharp original using a smoothstep distance
 * mask from the horizontal focal band.
 */
int apply_tilt_shift(const Image *src, Image *dst)
{
    if (!src || !src->data || !dst) return 0;
    if (!image_alloc_like(src, dst)) return 0;

    int w = src->width;
    int h = src->height;
    int ch = src->channels;
    size_t count = (size_t)w * (size_t)h * (size_t)ch;

    uint8_t *tmp = (uint8_t *)malloc(count);
    uint8_t *blur = (uint8_t *)malloc(count);
    if (!tmp || !blur) {
        free(tmp);
        free(blur);
        return 0;
    }

    int radius = (w < h ? w : h) / 70;
    if (radius < 3) radius = 3;
    if (radius > 14) radius = 14;

    /* Pass 1: horizontal box blur src -> tmp */
#ifdef _OPENMP
#pragma omp parallel for schedule(static)
#endif
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            int sum_r = 0, sum_g = 0, sum_b = 0;
            int n = 0;
            int x0 = clamp_int(x - radius, 0, w - 1);
            int x1 = clamp_int(x + radius, 0, w - 1);
            for (int kx = x0; kx <= x1; kx++) {
                size_t idx = ((size_t)y * (size_t)w + (size_t)kx) * (size_t)ch;
                sum_r += src->data[idx + 0];
                sum_g += src->data[idx + 1];
                sum_b += src->data[idx + 2];
                n++;
            }
            size_t out_idx = ((size_t)y * (size_t)w + (size_t)x) * (size_t)ch;
            tmp[out_idx + 0] = (uint8_t)(sum_r / n);
            tmp[out_idx + 1] = (uint8_t)(sum_g / n);
            tmp[out_idx + 2] = (uint8_t)(sum_b / n);
            tmp[out_idx + 3] = src->data[out_idx + 3];
        }
    }

    /* Pass 2: vertical box blur tmp -> blur */
#ifdef _OPENMP
#pragma omp parallel for schedule(static)
#endif
    for (int y = 0; y < h; y++) {
        int y0 = clamp_int(y - radius, 0, h - 1);
        int y1 = clamp_int(y + radius, 0, h - 1);
        for (int x = 0; x < w; x++) {
            int sum_r = 0, sum_g = 0, sum_b = 0;
            int n = 0;
            for (int ky = y0; ky <= y1; ky++) {
                size_t idx = ((size_t)ky * (size_t)w + (size_t)x) * (size_t)ch;
                sum_r += tmp[idx + 0];
                sum_g += tmp[idx + 1];
                sum_b += tmp[idx + 2];
                n++;
            }
            size_t out_idx = ((size_t)y * (size_t)w + (size_t)x) * (size_t)ch;
            blur[out_idx + 0] = (uint8_t)(sum_r / n);
            blur[out_idx + 1] = (uint8_t)(sum_g / n);
            blur[out_idx + 2] = (uint8_t)(sum_b / n);
            blur[out_idx + 3] = src->data[out_idx + 3];
        }
    }

    /* Focal band centered at 52% height, half-width 14%, transition 22% */
    float focus_y = 0.52f;
    float half_band = 0.14f;
    float falloff = 0.22f;
    float sat_boost = 1.28f;

#ifdef _OPENMP
#pragma omp parallel for schedule(static)
#endif
    for (int y = 0; y < h; y++) {
        float ny = (float)y / (float)(h > 1 ? h - 1 : 1);
        float dist = fabsf(ny - focus_y);
        float t = clamp_float((dist - half_band) / falloff, 0.0f, 1.0f);
        /* Smoothstep: 3t^2 - 2t^3 for a gentle optical transition */
        float blur_mix = t * t * (3.0f - 2.0f * t);

        for (int x = 0; x < w; x++) {
            size_t idx = ((size_t)y * (size_t)w + (size_t)x) * (size_t)ch;
            float r = src->data[idx + 0] * (1.0f - blur_mix) + blur[idx + 0] * blur_mix;
            float g = src->data[idx + 1] * (1.0f - blur_mix) + blur[idx + 1] * blur_mix;
            float b = src->data[idx + 2] * (1.0f - blur_mix) + blur[idx + 2] * blur_mix;

            /* Miniature-look saturation boost around luminance */
            float lum = 0.2126f * r + 0.7152f * g + 0.0722f * b;
            r = lum + (r - lum) * sat_boost;
            g = lum + (g - lum) * sat_boost;
            b = lum + (b - lum) * sat_boost;

            dst->data[idx + 0] = to_u8(r);
            dst->data[idx + 1] = to_u8(g);
            dst->data[idx + 2] = to_u8(b);
            dst->data[idx + 3] = src->data[idx + 3];
        }
    }

    free(tmp);
    free(blur);
    return 1;
}
