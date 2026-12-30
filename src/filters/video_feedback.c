#include "image.h"
#include "color.h"

#include <math.h>
#include <stdint.h>

/*
 * Video Feedback Effect
 * ---------------------
 * Concept: Simulates pointing a camera at its own monitor. We recursively
 * blend the original image with several progressively zoomed, slightly
 * rotated, and color-shifted echoes of itself:
 *
 *   C_out(p) = (1 - a) * I(p) + a * sum_k w_k * T_k(I)(p)
 *
 * where each transform T_k scales inward around the image center and rotates
 * by a small angle, creating a hypnotic Droste-like tunnel.
 */

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

int apply_video_feedback(const Image *src, Image *dst)
{
    if (!src || !src->data || !dst) return 0;
    if (!image_alloc_like(src, dst)) return 0;

    const int w = src->width;
    const int h = src->height;
    const float cx = (w - 1) * 0.5f;
    const float cy = (h - 1) * 0.5f;

    const int echoes = 5;
    const float scale_step = 0.86f;
    const float angle_step = 0.085f; /* radians per echo */
    const float decay = 0.62f;

    int y;
#ifdef _OPENMP
#pragma omp parallel for schedule(static)
#endif
    for (y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            uint8_t base[4];
            image_get_pixel(src, x, y, base);

            float acc_r = (float)base[0];
            float acc_g = (float)base[1];
            float acc_b = (float)base[2];
            float weight_sum = 1.0f;

            float dx = (float)x - cx;
            float dy = (float)y - cy;

            float scale = 1.0f;
            float angle = 0.0f;
            float weight = 1.0f;

            for (int k = 1; k <= echoes; ++k) {
                scale *= scale_step;
                angle += angle_step;
                weight *= decay;

                float inv_s = 1.0f / scale;
                float c = cosf(angle);
                float s = sinf(angle);

                float sx = cx + (dx * c - dy * s) * inv_s;
                float sy = cy + (dx * s + dy * c) * inv_s;

                if (sx >= 0.0f && sx < (float)w && sy >= 0.0f && sy < (float)h) {
                    uint8_t echo_px[4];
                    image_sample_bilinear(src, sx, sy, echo_px);

                    /* Slight analog hue drift across feedback generations */
                    float r = (float)echo_px[0] * (1.0f + 0.06f * (float)k);
                    float g = (float)echo_px[1] * 0.96f;
                    float b = (float)echo_px[2] * (1.0f - 0.04f * (float)k);

                    acc_r += r * weight;
                    acc_g += g * weight;
                    acc_b += b * weight;
                    weight_sum += weight;
                }
            }

            uint8_t out[4];
            out[0] = to_u8(acc_r / weight_sum);
            out[1] = to_u8(acc_g / weight_sum);
            out[2] = to_u8(acc_b / weight_sum);
            out[3] = base[3];
            image_set_pixel(dst, x, y, out);
        }
    }

    return 1;
}
