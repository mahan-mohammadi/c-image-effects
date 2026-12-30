#include "filters.h"
#include "color.h"

#include <math.h>

/**
 * Palette Knife Effect: Broad, flat directional strokes with crisp edges.
 *
 * Concept:
 *   A palette knife scrapes pigment across the canvas in flat, angular slabs
 *   rather than round brush dots. Here we partition the image into elongated
 *   rotated cells along a diagonal stroke direction, sample the dominant
 *   color from the cell center with slight luminance quantization, and add
 *   a thin bright/dark bevel along the trailing edge of each slab to mimic
 *   the ridge left by the steel blade.
 */
int apply_palette_knife(const Image *src, Image *dst)
{
    if (!src || !dst || !src->data) return 0;
    if (!image_alloc_like(src, dst)) return 0;

    const int w = src->width;
    const int h = src->height;

    /* Rotate sampling coordinates by ~28 degrees for dynamic knife strokes. */
    const float angle = 0.4887f;
    const float ca = cosf(angle);
    const float sa = sinf(angle);

    /* Elongated stroke cell dimensions (long along u, narrow along v). */
    const float stroke_len = 14.0f;
    const float stroke_wid = 5.5f;

    int y;
#ifdef _OPENMP
#pragma omp parallel for schedule(static)
#endif
    for (y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            float fx = (float)x;
            float fy = (float)y;

            /* Project pixel into rotated stroke-space (u, v). */
            float u =  fx * ca + fy * sa;
            float v = -fx * sa + fy * ca;

            /* Snap to the nearest flat knife slab cell. */
            float cu = floorf(u / stroke_len);
            float cv = floorf(v / stroke_wid);

            /* Local fractional position inside the slab [0, 1). */
            float lu = (u / stroke_len) - cu;
            float lv = (v / stroke_wid) - cv;

            /* Map cell center back to image coordinates. */
            float center_u = (cu + 0.5f) * stroke_len;
            float center_v = (cv + 0.5f) * stroke_wid;
            float sx = center_u * ca - center_v * sa;
            float sy = center_u * sa + center_v * ca;

            uint8_t base[4];
            image_sample_bilinear(src, sx, sy, base);

            /* Slight color quantization gives the flat opaque slab look. */
            const float levels = 12.0f;
            float r = floorf((float)base[0] / 255.0f * levels + 0.5f) / levels * 255.0f;
            float g = floorf((float)base[1] / 255.0f * levels + 0.5f) / levels * 255.0f;
            float b = floorf((float)base[2] / 255.0f * levels + 0.5f) / levels * 255.0f;

            /* Ridge bevel where the blade lifts off the canvas. */
            float ridge = 1.0f;
            if (lu > 0.88f || lv > 0.86f) {
                ridge = 1.14f;
            } else if (lu < 0.08f || lv < 0.10f) {
                ridge = 0.88f;
            }

            uint8_t orig[4];
            image_get_pixel(src, x, y, orig);

            uint8_t out[4];
            out[0] = to_u8(r * ridge);
            out[1] = to_u8(g * ridge);
            out[2] = to_u8(b * ridge);
            out[3] = orig[3];
            image_set_pixel(dst, x, y, out);
        }
    }

    return 1;
}
