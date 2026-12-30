#include "image.h"
#include "color.h"
#include <math.h>
#include <stddef.h>
#include <stdint.h>

/**
 * Newspaper-style halftone dot screen effect.
 *
 * How it works:
 * Traditional printmaking simulates continuous shades of gray using a regular
 * grid of solid ink dots of varying size. Here we partition the image into
 * square cells, measure the average perceived brightness (Rec. 709 luminance)
 * in each cell, and draw a dark circular dot whose radius grows as the cell
 * gets darker. A 1-pixel anti-aliased edge transition prevents jagged dots.
 */
int apply_halftone(const Image *src, Image *dst)
{
    if (!src || !src->data || !dst) return -1;
    if (image_alloc_like(src, dst) != 0) return -1;

    const int cell_size = 6;
    const float max_radius = (float)cell_size * 0.62f;
    const Color paper = { 248, 245, 238, 255 };
    const Color ink   = {  18,  18,  20, 255 };

    for (int cy = 0; cy < src->height; cy += cell_size) {
        int y_end = clamp_int(cy + cell_size, 0, src->height);
        float center_y = (float)cy + (float)cell_size * 0.5f;

        for (int cx = 0; cx < src->width; cx += cell_size) {
            int x_end = clamp_int(cx + cell_size, 0, src->width);
            float center_x = (float)cx + (float)cell_size * 0.5f;

            /* 1. Compute average luminance inside this cell. */
            float lum_sum = 0.0f;
            int count = 0;
            for (int y = cy; y < y_end; ++y) {
                for (int x = cx; x < x_end; ++x) {
                    uint8_t px[4];
                    image_get_pixel(src, x, y, px);
                    lum_sum += rgb_luminance(px[0], px[1], px[2]);
                    ++count;
                }
            }
            float avg_lum = (count > 0) ? (lum_sum / (float)count) : 1.0f;

            /* 2. Darker areas get larger dots; area scales linearly with darkness. */
            float darkness = clamp_float(1.0f - avg_lum, 0.0f, 1.0f);
            float radius = max_radius * sqrtf(darkness);

            /* 3. Render the anti-aliased circular dot for every pixel in the cell. */
            for (int y = cy; y < y_end; ++y) {
                float dy = ((float)y + 0.5f) - center_y;
                for (int x = cx; x < x_end; ++x) {
                    float dx = ((float)x + 0.5f) - center_x;
                    float dist = sqrtf(dx * dx + dy * dy);

                    /* Smooth coverage: 1.0 inside the dot, 0.0 outside. */
                    float coverage = clamp_float(radius - dist + 0.5f, 0.0f, 1.0f);
                    Color out_col = color_lerp(paper, ink, coverage);

                    uint8_t orig[4];
                    image_get_pixel(src, x, y, orig);
                    uint8_t out_px[4] = { out_col.r, out_col.g, out_col.b, orig[3] };
                    image_set_pixel(dst, x, y, out_px);
                }
            }
        }
    }

    return 0;
}
