#include "filters.h"
#include "color.h"

#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/*
 * Weighted Voronoi Stippling (Secord, 2002)
 *
 * Concept:
 *   Represent an image as a constellation of discrete ink dots ("stipples").
 *   Darker regions attract more dots so the eye perceives shading from dot
 *   density rather than continuous gray levels.
 *
 * Math:
 *   We approximate Lloyd's relaxation algorithm weighted by darkness
 *   w(x, y) = 1 - luminance(x, y):
 *     1. Place N seed points using rejection sampling proportional to w(x, y).
 *     2. Partition the image into Voronoi cells (each pixel joins its nearest
 *        seed). Using a spatial grid makes nearest-neighbor search fast.
 *     3. Move each seed to the weighted centroid of its cell:
 *          c_x = sum(w * x) / sum(w),  c_y = sum(w * y) / sum(w)
 *     4. Repeat for a few iterations, then draw dark circular dots on a warm
 *        paper background.
 */

static uint32_t xorshift32(uint32_t *state)
{
    uint32_t x = *state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *state = x;
    return x;
}

static float rand01(uint32_t *state)
{
    return (float)(xorshift32(state) & 0x00FFFFFFu) / 16777216.0f;
}

static void draw_dot(Image *dst, float cx, float cy, float radius,
                     const uint8_t color[3])
{
    int x0 = (int)floorf(cx - radius - 1.0f);
    int x1 = (int)ceilf(cx + radius + 1.0f);
    int y0 = (int)floorf(cy - radius - 1.0f);
    int y1 = (int)ceilf(cy + radius + 1.0f);

    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 >= dst->width) x1 = dst->width - 1;
    if (y1 >= dst->height) y1 = dst->height - 1;

    for (int y = y0; y <= y1; y++) {
        for (int x = x0; x <= x1; x++) {
            float dx = (float)x - cx;
            float dy = (float)y - cy;
            float d = sqrtf(dx * dx + dy * dy);
            float cov = clamp_float(radius + 0.5f - d, 0.0f, 1.0f);
            if (cov <= 0.0f) continue;

            size_t idx = pixel_index(dst, x, y);
            dst->data[idx + 0] = to_u8(dst->data[idx + 0] * (1.0f - cov) + color[0] * cov);
            dst->data[idx + 1] = to_u8(dst->data[idx + 1] * (1.0f - cov) + color[1] * cov);
            dst->data[idx + 2] = to_u8(dst->data[idx + 2] * (1.0f - cov) + color[2] * cov);
            dst->data[idx + 3] = 255;
        }
    }
}

int apply_voronoi_stippling(const Image *src, Image *dst)
{
    if (!src || !src->data || !dst) return -1;
    if (image_alloc_like(src, dst) != 0) return -1;

    const int w = src->width;
    const int h = src->height;
    const size_t n_pix = (size_t)w * (size_t)h;

    /* Precompute darkness weights in [0, 1]. */
    float *weight = (float *)malloc(n_pix * sizeof(float));
    if (!weight) return -1;

    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            uint8_t px[4];
            image_get_pixel(src, x, y, px);
            float lum = rgb_luminance(px[0], px[1], px[2]);
            float dk = 1.0f - lum;
            /* Slight power curve boosts contrast in shadows vs highlights. */
            weight[(size_t)y * (size_t)w + (size_t)x] = dk * dk + 0.01f;
        }
    }

    /* Choose a balanced number of stipples proportional to image area. */
    int num_sites = (int)(n_pix / 220);
    num_sites = clamp_int(num_sites, 120, 1200);

    float *sx = (float *)malloc((size_t)num_sites * sizeof(float));
    float *sy = (float *)malloc((size_t)num_sites * sizeof(float));
    float *sum_x = (float *)malloc((size_t)num_sites * sizeof(float));
    float *sum_y = (float *)malloc((size_t)num_sites * sizeof(float));
    float *sum_w = (float *)malloc((size_t)num_sites * sizeof(float));

    if (!sx || !sy || !sum_x || !sum_y || !sum_w) {
        free(weight);
        free(sx);
        free(sy);
        free(sum_x);
        free(sum_y);
        free(sum_w);
        return -1;
    }

    uint32_t rng = 0xC0FFEE42u;
    for (int i = 0; i < num_sites; i++) {
        int placed = 0;
        for (int tries = 0; tries < 64; tries++) {
            float rx = rand01(&rng) * (float)(w - 1);
            float ry = rand01(&rng) * (float)(h - 1);
            float dw = weight[(size_t)(int)ry * (size_t)w + (size_t)(int)rx];
            if (rand01(&rng) <= dw) {
                sx[i] = rx;
                sy[i] = ry;
                placed = 1;
                break;
            }
        }
        if (!placed) {
            sx[i] = rand01(&rng) * (float)(w - 1);
            sy[i] = rand01(&rng) * (float)(h - 1);
        }
    }

    /* Run Lloyd's relaxation on a strided grid for speed. */
    const int step = (w * h > 300000) ? 3 : 2;
    const int iterations = 4;

    for (int it = 0; it < iterations; it++) {
        memset(sum_x, 0, (size_t)num_sites * sizeof(float));
        memset(sum_y, 0, (size_t)num_sites * sizeof(float));
        memset(sum_w, 0, (size_t)num_sites * sizeof(float));

        for (int y = 0; y < h; y += step) {
            for (int x = 0; x < w; x += step) {
                int best = 0;
                float best_d2 = 1e30f;
                float fx = (float)x;
                float fy = (float)y;

                for (int i = 0; i < num_sites; i++) {
                    float dx = fx - sx[i];
                    float dy = fy - sy[i];
                    float d2 = dx * dx + dy * dy;
                    if (d2 < best_d2) {
                        best_d2 = d2;
                        best = i;
                    }
                }

                float dw = weight[(size_t)y * (size_t)w + (size_t)x];
                sum_x[best] += fx * dw;
                sum_y[best] += fy * dw;
                sum_w[best] += dw;
            }
        }

        for (int i = 0; i < num_sites; i++) {
            if (sum_w[i] > 1e-5f) {
                sx[i] = clamp_float(sum_x[i] / sum_w[i], 0.0f, (float)(w - 1));
                sy[i] = clamp_float(sum_y[i] / sum_w[i], 0.0f, (float)(h - 1));
            }
        }
    }

    /* Warm off-white paper background. */
    for (size_t i = 0; i < n_pix; i++) {
        dst->data[i * 4 + 0] = 248;
        dst->data[i * 4 + 1] = 245;
        dst->data[i * 4 + 2] = 238;
        dst->data[i * 4 + 3] = 255;
    }

    /* Draw each stipple sized slightly by local darkness. */
    const uint8_t ink[3] = {20, 22, 28};
    const float base_r = sqrtf((float)(w * h) / (float)num_sites) * 0.16f;

    for (int i = 0; i < num_sites; i++) {
        int ix = clamp_int((int)(sx[i] + 0.5f), 0, w - 1);
        int iy = clamp_int((int)(sy[i] + 0.5f), 0, h - 1);
        float dk = sqrtf(weight[(size_t)iy * (size_t)w + (size_t)ix]);
        float r = clamp_float(base_r * (0.45f + 1.15f * dk), 0.7f, 4.5f);
        draw_dot(dst, sx[i], sy[i], r, ink);
    }

    free(weight);
    free(sx);
    free(sy);
    free(sum_x);
    free(sum_y);
    free(sum_w);
    return 0;
}
