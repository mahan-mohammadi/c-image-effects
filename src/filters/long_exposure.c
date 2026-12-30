#include "image.h"
#include "color.h"

#include <math.h>

/**
 * Simulated long-exposure motion blur.
 *
 * A long shutter exposure integrates light from a moving scene over time.
 * Here we simulate a gentle rotational + diagonal camera pan by averaging
 * samples along a smooth path around each pixel using bilinear sampling,
 * weighted slightly toward the center so key structures remain readable.
 */
int apply_long_exposure(const Image *src, Image *dst)
{
    if (!src || !src->data || !dst) return 0;
    if (!image_alloc_like(src, dst)) return 0;

    int w = src->width;
    int h = src->height;
    int ch = src->channels;
    float cx = (float)(w - 1) * 0.5f;
    float cy = (float)(h - 1) * 0.5f;

    const int samples = 13;
    const float max_angle = 0.035f; /* ~2 degrees of rotational drag */
    const float diag_shift = (float)(w < h ? w : h) * 0.012f;

    int y;
#ifdef _OPENMP
#pragma omp parallel for schedule(static)
#endif
    for (y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            float dx = (float)x - cx;
            float dy = (float)y - cy;

            float sum_r = 0.0f, sum_g = 0.0f, sum_b = 0.0f;
            float wsum = 0.0f;

            for (int i = 0; i < samples; i++) {
                float t = ((float)i / (float)(samples - 1)) * 2.0f - 1.0f;
                float angle = t * max_angle;
                float ca = cosf(angle);
                float sa = sinf(angle);

                float sx = cx + dx * ca - dy * sa + t * diag_shift;
                float sy = cy + dx * sa + dy * ca - t * diag_shift * 0.35f;

                /* Mild Gaussian weighting toward the middle of the exposure */
                float weight = expf(-(t * t) * 1.4f);
                uint8_t px[4];
                image_sample_bilinear(src, sx, sy, px);

                sum_r += (float)px[0] * weight;
                sum_g += (float)px[1] * weight;
                sum_b += (float)px[2] * weight;
                wsum += weight;
            }

            size_t idx = ((size_t)y * (size_t)w + (size_t)x) * (size_t)ch;
            float inv_w = 1.0f / wsum;
            dst->data[idx + 0] = to_u8(sum_r * inv_w);
            dst->data[idx + 1] = to_u8(sum_g * inv_w);
            dst->data[idx + 2] = to_u8(sum_b * inv_w);
            dst->data[idx + 3] = src->data[idx + 3];
        }
    }

    return 1;
}
