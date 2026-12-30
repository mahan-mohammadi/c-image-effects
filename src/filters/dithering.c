#include "image.h"
#include "color.h"

#include <stdint.h>
#include <stdlib.h>

/*
 * Dithering Effect (Floyd-Steinberg Error Diffusion)
 * --------------------------------------------------
 * Concept: Quantizes each color channel to a small number of discrete levels
 * while pushing the quantization error forward to neighboring unprocessed
 * pixels using the classic Floyd-Steinberg weights:
 *
 *           [  *  ] [ 7/16 ]
 *   [ 3/16] [ 5/16] [ 1/16 ]
 *
 * Because the sum of weights is 16/16 = 1, the local average brightness is
 * preserved, creating the illusion of smooth gradients from a tiny palette.
 */

int apply_dithering(const Image *src, Image *dst)
{
    if (!src || !src->data || !dst) return -1;
    if (image_alloc_like(src, dst) != 0) return -1;

    const int w = src->width;
    const int h = src->height;
    const size_t total = (size_t)w * (size_t)h;

    float *buf = (float *)malloc(total * 3u * sizeof(float));
    if (!buf) return -1;

    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            uint8_t px[4];
            image_get_pixel(src, x, y, px);
            size_t idx = ((size_t)y * (size_t)w + (size_t)x) * 3u;
            buf[idx + 0] = (float)px[0];
            buf[idx + 1] = (float)px[1];
            buf[idx + 2] = (float)px[2];
        }
    }

    const float levels = 4.0f; /* 4 levels per channel -> 64-color palette */
    const float step = 255.0f / (levels - 1.0f);

    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            size_t idx = ((size_t)y * (size_t)w + (size_t)x) * 3u;

            uint8_t src_px[4];
            image_get_pixel(src, x, y, src_px);
            uint8_t out[4];
            out[3] = src_px[3];

            for (int c = 0; c < 3; ++c) {
                float old_val = clamp_float(buf[idx + (size_t)c], 0.0f, 255.0f);
                float q = (float)((int)(old_val / step + 0.5f)) * step;
                float new_val = clamp_float(q, 0.0f, 255.0f);
                float err = old_val - new_val;

                out[c] = to_u8(new_val);

                if (x + 1 < w) {
                    buf[idx + 3u + (size_t)c] += err * (7.0f / 16.0f);
                }
                if (y + 1 < h) {
                    size_t next_row = idx + (size_t)w * 3u;
                    if (x > 0) {
                        buf[next_row - 3u + (size_t)c] += err * (3.0f / 16.0f);
                    }
                    buf[next_row + (size_t)c] += err * (5.0f / 16.0f);
                    if (x + 1 < w) {
                        buf[next_row + 3u + (size_t)c] += err * (1.0f / 16.0f);
                    }
                }
            }

            image_set_pixel(dst, x, y, out);
        }
    }

    free(buf);
    return 0;
}
