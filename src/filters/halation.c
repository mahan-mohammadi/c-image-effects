#include "filters.h"
#include "color.h"

#include <stdlib.h>

/**
 * Halation simulates bright light passing through film emulsion, reflecting
 * off the camera's backing plate, and scattering back into the red-sensitive
 * layer. This produces a soft red-orange glow around specular highlights.
 *
 * Pipeline:
 * 1. Extract a bright-pass mask from pixels above a luminance threshold.
 * 2. Blur the bright-pass mask with a separable 1D box blur (two passes
 *    approximate a smooth Gaussian falloff) in O(W*H*radius).
 * 3. Additively composite the blurred glow onto the original image with
 *    red-orange weighting (1.0 R, 0.35 G, 0.08 B).
 */
static void box_blur_h(const float *src, float *dst, int w, int h, int radius)
{
    const float inv = 1.0f / (float)(2 * radius + 1);
    for (int y = 0; y < h; ++y) {
        const float *row_in = src + (size_t)y * (size_t)w;
        float *row_out = dst + (size_t)y * (size_t)w;
        float sum = 0.0f;

        for (int k = -radius; k <= radius; ++k) {
            sum += row_in[clamp_int(k, 0, w - 1)];
        }
        row_out[0] = sum * inv;

        for (int x = 1; x < w; ++x) {
            const int x_add = clamp_int(x + radius, 0, w - 1);
            const int x_sub = clamp_int(x - radius - 1, 0, w - 1);
            sum += row_in[x_add] - row_in[x_sub];
            row_out[x] = sum * inv;
        }
    }
}

static void box_blur_v(const float *src, float *dst, int w, int h, int radius)
{
    const float inv = 1.0f / (float)(2 * radius + 1);
    for (int x = 0; x < w; ++x) {
        float sum = 0.0f;
        for (int k = -radius; k <= radius; ++k) {
            sum += src[(size_t)clamp_int(k, 0, h - 1) * (size_t)w + (size_t)x];
        }
        dst[x] = sum * inv;

        for (int y = 1; y < h; ++y) {
            const int y_add = clamp_int(y + radius, 0, h - 1);
            const int y_sub = clamp_int(y - radius - 1, 0, h - 1);
            sum += src[(size_t)y_add * (size_t)w + (size_t)x]
                 - src[(size_t)y_sub * (size_t)w + (size_t)x];
            dst[(size_t)y * (size_t)w + (size_t)x] = sum * inv;
        }
    }
}

int apply_halation(const Image *src, Image *dst)
{
    if (!src || !src->data || !dst) return -1;
    if (image_alloc_like(src, dst) != 0) return -1;

    const int w = src->width;
    const int h = src->height;
    const size_t total = (size_t)w * (size_t)h;

    float *buf_a = (float *)malloc(total * sizeof(float));
    float *buf_b = (float *)malloc(total * sizeof(float));
    if (!buf_a || !buf_b) {
        free(buf_a);
        free(buf_b);
        return -1;
    }

    /* 1. Bright-pass extraction */
    const float threshold = 0.68f;
    const float inv_range = 1.0f / (1.0f - threshold);
    for (size_t i = 0; i < total; ++i) {
        const size_t idx = i * (size_t)src->channels;
        const float lum = rgb_luminance(src->data[idx + 0],
                                        src->data[idx + 1],
                                        src->data[idx + 2]);
        buf_a[i] = (lum > threshold) ? (lum - threshold) * inv_range : 0.0f;
    }

    /* 2. Two-pass separable box blur for soft glow */
    const int radius = clamp_int((w < h ? w : h) / 60, 3, 18);
    box_blur_h(buf_a, buf_b, w, h, radius);
    box_blur_v(buf_b, buf_a, w, h, radius);
    box_blur_h(buf_a, buf_b, w, h, radius);
    box_blur_v(buf_b, buf_a, w, h, radius);

    /* 3. Additive red-orange halation blend */
    const float intensity = 0.85f;
    for (size_t i = 0; i < total; ++i) {
        const size_t idx = i * (size_t)src->channels;
        const float glow = buf_a[i] * intensity;

        const float r = (float)src->data[idx + 0] + glow * 255.0f;
        const float g = (float)src->data[idx + 1] + glow * 255.0f * 0.35f;
        const float b = (float)src->data[idx + 2] + glow * 255.0f * 0.08f;

        dst->data[idx + 0] = to_u8(r);
        dst->data[idx + 1] = to_u8(g);
        dst->data[idx + 2] = to_u8(b);
        dst->data[idx + 3] = src->data[idx + 3];
    }

    free(buf_a);
    free(buf_b);
    return 0;
}
