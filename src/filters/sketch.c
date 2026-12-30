#include "image.h"
#include "color.h"
#include <math.h>
#include <stddef.h>
#include <stdint.h>

static float sample_lum_clamped(const Image *img, int x, int y)
{
    int cx = clamp_int(x, 0, img->width - 1);
    int cy = clamp_int(y, 0, img->height - 1);
    uint8_t px[4];
    image_get_pixel(img, cx, cy, px);
    return rgb_luminance(px[0], px[1], px[2]);
}

/**
 * Pencil sketch effect using Sobel edge detection.
 *
 * How it works:
 * A pencil drawing emphasizes boundaries where brightness changes rapidly.
 * For each pixel we sample its 3x3 neighborhood luminance and apply the Sobel
 * horizontal (Gx) and vertical (Gy) derivative kernels. The gradient magnitude
 * sqrt(Gx^2 + Gy^2) measures edge strength: flat regions stay light paper
 * while strong edges are rendered as dark graphite strokes.
 */
int apply_sketch(const Image *src, Image *dst)
{
    if (!src || !src->data || !dst) return -1;
    if (image_alloc_like(src, dst) != 0) return -1;

    const Color paper    = { 248, 245, 238, 255 };
    const Color graphite = {  28,  28,  32, 255 };
    const float gain = 2.2f;

    for (int y = 0; y < src->height; ++y) {
        for (int x = 0; x < src->width; ++x) {
            float tl = sample_lum_clamped(src, x - 1, y - 1);
            float tc = sample_lum_clamped(src, x,     y - 1);
            float tr = sample_lum_clamped(src, x + 1, y - 1);
            float ml = sample_lum_clamped(src, x - 1, y);
            float mr = sample_lum_clamped(src, x + 1, y);
            float bl = sample_lum_clamped(src, x - 1, y + 1);
            float bc = sample_lum_clamped(src, x,     y + 1);
            float br = sample_lum_clamped(src, x + 1, y + 1);

            /* Sobel horizontal and vertical gradient approximations. */
            float gx = (-tl + tr) + 2.0f * (-ml + mr) + (-bl + br);
            float gy = (-tl - 2.0f * tc - tr) + (bl + 2.0f * bc + br);

            float edge = clamp_float(sqrtf(gx * gx + gy * gy) * gain, 0.0f, 1.0f);
            Color out_col = color_lerp(paper, graphite, edge);

            uint8_t orig[4];
            image_get_pixel(src, x, y, orig);
            uint8_t out_px[4] = { out_col.r, out_col.g, out_col.b, orig[3] };
            image_set_pixel(dst, x, y, out_px);
        }
    }

    return 0;
}
