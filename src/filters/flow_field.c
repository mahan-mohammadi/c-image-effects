#include "filters.h"
#include "color.h"

#include <math.h>
#include <stdint.h>
#include <stdlib.h>

/*
 * Flow Field (Line Integral Convolution) Filter
 *
 * Concept:
 *   Compute the image gradient (dx, dy) at every pixel, then rotate it by 90
 *   degrees to obtain the tangent vector field (-dy, dx) that flows along
 *   isophotes (contours of constant brightness).
 *
 * Math:
 *   For each pixel (x, y), we integrate forward and backward along the
 *   normalized tangent vector field for L steps, averaging the sampled colors:
 *     p_{k+1} = p_k + h * T(p_k)
 *   This produces silky, painterly brush strokes that naturally wrap around
 *   every object boundary in the image.
 */

static float sample_lum(const float *lum, int w, int h, int x, int y)
{
    x = clamp_int(x, 0, w - 1);
    y = clamp_int(y, 0, h - 1);
    return lum[(size_t)y * (size_t)w + (size_t)x];
}

int apply_flow_field(const Image *src, Image *dst)
{
    if (!src || !src->data || !dst) return -1;
    if (image_alloc_like(src, dst) != 0) return -1;

    const int w = src->width;
    const int h = src->height;
    const size_t n_pix = (size_t)w * (size_t)h;

    float *lum = (float *)malloc(n_pix * sizeof(float));
    float *tx = (float *)malloc(n_pix * sizeof(float));
    float *ty = (float *)malloc(n_pix * sizeof(float));

    if (!lum || !tx || !ty) {
        free(lum);
        free(tx);
        free(ty);
        return -1;
    }

    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            uint8_t px[4];
            image_get_pixel(src, x, y, px);
            lum[(size_t)y * (size_t)w + (size_t)x] = rgb_luminance(px[0], px[1], px[2]);
        }
    }

    /* Compute Sobel gradient and rotate 90 deg to get the tangent flow field. */
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            float tl = sample_lum(lum, w, h, x - 1, y - 1);
            float tc = sample_lum(lum, w, h, x,     y - 1);
            float tr = sample_lum(lum, w, h, x + 1, y - 1);
            float ml = sample_lum(lum, w, h, x - 1, y);
            float mr = sample_lum(lum, w, h, x + 1, y);
            float bl = sample_lum(lum, w, h, x - 1, y + 1);
            float bc = sample_lum(lum, w, h, x,     y + 1);
            float br = sample_lum(lum, w, h, x + 1, y + 1);

            float gx = (tr + 2.0f * mr + br) - (tl + 2.0f * ml + bl);
            float gy = (bl + 2.0f * bc + br) - (tl + 2.0f * tc + tr);

            float mag = sqrtf(gx * gx + gy * gy);
            size_t idx = (size_t)y * (size_t)w + (size_t)x;

            if (mag > 1e-4f) {
                /* Rotate (gx, gy) by 90 degrees -> (-gy, gx). */
                tx[idx] = -gy / mag;
                ty[idx] = gx / mag;
            } else {
                /* Gentle swirling fallback in flat regions so strokes still flow. */
                float angle = 0.03f * (float)x + 0.02f * (float)y;
                tx[idx] = cosf(angle);
                ty[idx] = sinf(angle);
            }
        }
    }

    const int half_len = 9;
    const float step = 1.15f;

    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            float r_acc = 0.0f, g_acc = 0.0f, b_acc = 0.0f;
            float w_acc = 0.0f;

            /* Trace forward and backward along the streamline. */
            for (int dir = -1; dir <= 1; dir += 2) {
                float px = (float)x;
                float py = (float)y;
                for (int s = 0; s < half_len; s++) {
                    if (s == 0 && dir == 1) continue; /* Avoid double counting center. */

                    uint8_t c[4];
                    image_sample_bilinear(src, px, py, c);
                    float kw = 1.0f - (float)s / (float)(half_len + 1);
                    r_acc += (float)c[0] * kw;
                    g_acc += (float)c[1] * kw;
                    b_acc += (float)c[2] * kw;
                    w_acc += kw;

                    int ix = clamp_int((int)(px + 0.5f), 0, w - 1);
                    int iy = clamp_int((int)(py + 0.5f), 0, h - 1);
                    size_t tidx = (size_t)iy * (size_t)w + (size_t)ix;
                    px += (float)dir * tx[tidx] * step;
                    py += (float)dir * ty[tidx] * step;
                    px = clamp_float(px, 0.0f, (float)(w - 1));
                    py = clamp_float(py, 0.0f, (float)(h - 1));
                }
            }

            uint8_t src_px[4];
            image_get_pixel(src, x, y, src_px);
            float inv = (w_acc > 0.0f) ? (1.0f / w_acc) : 1.0f;
            uint8_t out[4] = {
                to_u8(r_acc * inv),
                to_u8(g_acc * inv),
                to_u8(b_acc * inv),
                src_px[3]
            };
            image_set_pixel(dst, x, y, out);
        }
    }

    free(lum);
    free(tx);
    free(ty);
    return 0;
}
