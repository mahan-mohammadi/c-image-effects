#include "filters.h"
#include "color.h"

#include <math.h>
#include <stdint.h>
#include <stdlib.h>

/*
 * Adaptive Quadtree Subdivision
 *
 * Concept:
 *   Recursively split the image into 4 quadrants wherever a region has high
 *   color variance (detail/edges). Smooth regions remain large flat blocks,
 *   while detailed areas break down into crisp, tiny tiles.
 *
 * Math:
 *   For a rectangle R with N pixels, compute the mean (mu) and variance (var)
 *   of luminance:
 *     var = E[L^2] - (E[L])^2
 *   If sqrt(var) > threshold and the rectangle is larger than min_size,
 *   subdivide R into four child quadrants. Otherwise fill R with its mean
 *   RGB color and draw a subtle 1px border.
 */

static void quadtree_split(const Image *src, Image *dst,
                           int x0, int y0, int w, int h,
                           int min_size, float threshold)
{
    if (w <= 0 || h <= 0) return;

    double sum_r = 0.0, sum_g = 0.0, sum_b = 0.0;
    double sum_l = 0.0, sum_l2 = 0.0;
    const size_t n = (size_t)w * (size_t)h;

    for (int y = y0; y < y0 + h; y++) {
        for (int x = x0; x < x0 + w; x++) {
            uint8_t px[4];
            image_get_pixel(src, x, y, px);
            sum_r += px[0];
            sum_g += px[1];
            sum_b += px[2];
            float l = rgb_luminance(px[0], px[1], px[2]);
            sum_l += l;
            sum_l2 += (double)l * (double)l;
        }
    }

    double mean_l = sum_l / (double)n;
    double var = (sum_l2 / (double)n) - mean_l * mean_l;
    if (var < 0.0) var = 0.0;
    float stddev = (float)sqrt(var);

    if (stddev > threshold && w > min_size && h > min_size) {
        int hw = w / 2;
        int hh = h / 2;
        quadtree_split(src, dst, x0,      y0,      hw,     hh,     min_size, threshold);
        quadtree_split(src, dst, x0 + hw, y0,      w - hw, hh,     min_size, threshold);
        quadtree_split(src, dst, x0,      y0 + hh, hw,     h - hh, min_size, threshold);
        quadtree_split(src, dst, x0 + hw, y0 + hh, w - hw, h - hh, min_size, threshold);
        return;
    }

    uint8_t mr = to_u8((float)(sum_r / (double)n));
    uint8_t mg = to_u8((float)(sum_g / (double)n));
    uint8_t mb = to_u8((float)(sum_b / (double)n));

    uint8_t br = (uint8_t)(mr * 0.72f);
    uint8_t bg = (uint8_t)(mg * 0.72f);
    uint8_t bb = (uint8_t)(mb * 0.72f);

    for (int y = y0; y < y0 + h; y++) {
        for (int x = x0; x < x0 + w; x++) {
            int border = (x == x0 || y == y0);
            uint8_t out[4] = {
                border ? br : mr,
                border ? bg : mg,
                border ? bb : mb,
                255
            };
            image_set_pixel(dst, x, y, out);
        }
    }
}

int apply_quadtree(const Image *src, Image *dst)
{
    if (!src || !src->data || !dst) return -1;
    if (image_alloc_like(src, dst) != 0) return -1;

    quadtree_split(src, dst, 0, 0, src->width, src->height, 6, 0.055f);
    return 0;
}
