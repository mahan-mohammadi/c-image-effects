#include "filters.h"
#include "image.h"
#include "color.h"

#include <stdint.h>

/**
 * Mosaic Tile Filter
 *
 * How it works:
 * 1. Partition the image into non-overlapping square tiles (12x12 pixels).
 * 2. For each tile, accumulate the average RGBA color of all pixels inside it.
 * 3. Fill the interior of the tile with that average color, and draw a subtle
 *    grout border along the edges of each tile to evoke ceramic mosaic work.
 */
int apply_mosaic(const Image *src, Image *dst)
{
    if (!src || !dst || !src->data) {
        return -1;
    }
    if (image_alloc_like(src, dst) != 0) {
        return -1;
    }

    const int w = src->width;
    const int h = src->height;
    const int tile_size = 12;
    const Color grout = { 34, 34, 38, 255 };

    for (int ty = 0; ty < h; ty += tile_size) {
        int y_end = clamp_int(ty + tile_size, 0, h);
        for (int tx = 0; tx < w; tx += tile_size) {
            int x_end = clamp_int(tx + tile_size, 0, w);

            double sum_r = 0.0;
            double sum_g = 0.0;
            double sum_b = 0.0;
            double sum_a = 0.0;
            int count = 0;

            for (int y = ty; y < y_end; y++) {
                for (int x = tx; x < x_end; x++) {
                    uint8_t px[4];
                    image_get_pixel(src, x, y, px);
                    sum_r += (double)px[0];
                    sum_g += (double)px[1];
                    sum_b += (double)px[2];
                    sum_a += (double)px[3];
                    count++;
                }
            }

            double inv = count > 0 ? 1.0 / (double)count : 0.0;
            Color tile_color;
            tile_color.r = to_u8((float)(sum_r * inv));
            tile_color.g = to_u8((float)(sum_g * inv));
            tile_color.b = to_u8((float)(sum_b * inv));
            tile_color.a = to_u8((float)(sum_a * inv));

            Color edge_color = color_lerp(tile_color, grout, 0.72f);

            for (int y = ty; y < y_end; y++) {
                for (int x = tx; x < x_end; x++) {
                    int on_edge = (x == tx || y == ty);
                    Color c = on_edge ? edge_color : tile_color;
                    uint8_t out[4] = { c.r, c.g, c.b, c.a };
                    image_set_pixel(dst, x, y, out);
                }
            }
        }
    }

    return 0;
}
