/**
 * Pixelate Filter
 *
 * Divides the image into square blocks (block_size x block_size),
 * averages the color of each block, and fills the block with that color.
 */
#include "filters.h"

int apply_pixelate(const Image *src, Image *dst)
{
    if (!image_alloc_like(src, dst))
        return 0;

    const int block = 12;

    for (int by = 0; by < src->height; by += block) {
        for (int bx = 0; bx < src->width; bx += block) {
            int max_y = clamp_int(by + block, 0, src->height);
            int max_x = clamp_int(bx + block, 0, src->width);
            float sum[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
            int count = 0;

            for (int y = by; y < max_y; ++y) {
                for (int x = bx; x < max_x; ++x) {
                    uint8_t px[4];
                    image_get_pixel(src, x, y, px);
                    for (int c = 0; c < 4; ++c)
                        sum[c] += (float)px[c];
                    ++count;
                }
            }

            uint8_t avg[4] = {
                to_u8(sum[0] / (float)count),
                to_u8(sum[1] / (float)count),
                to_u8(sum[2] / (float)count),
                to_u8(sum[3] / (float)count)
            };

            for (int y = by; y < max_y; ++y) {
                for (int x = bx; x < max_x; ++x) {
                    image_set_pixel(dst, x, y, avg);
                }
            }
        }
    }

    return 1;
}
