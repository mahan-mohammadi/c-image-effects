/**
 * stippling.c - Stipple engraving effect.
 *
 * Concept & Math:
 *   Stippling builds continuous tone exclusively from discrete ink dots.
 *   Darker regions receive larger dots (or more densely packed dots), while
 *   highlights leave bare paper visible.
 *   1. Grid cells: The image is partitioned into small square cells of size
 *      CELL_SIZE x CELL_SIZE.
 *   2. Jittered dot centers: Each cell's dot center is deterministically
 *      jittered via hashing to avoid sterile machine-grid artifacts.
 *   3. Variable radius: Dot radius R is proportional to sqrt(darkness) so
 *      that dot area pi*R^2 scales linearly with local image darkness.
 */

#include "image.h"
#include "color.h"

#include <math.h>
#include <stdint.h>

static uint32_t hash2d(int x, int y)
{
    uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}

static float hash_float(int x, int y)
{
    return (float)(hash2d(x, y) & 0x00FFFFFFu) / (float)0x01000000u;
}

int apply_stippling(const Image *src, Image *dst)
{
    if (!src || !src->data || !dst) return -1;
    if (image_alloc_like(src, dst) != 0) return -1;

    const int cell = 5;
    const Color ink   = {  24,  22,  26, 255 };
    const Color paper = { 246, 240, 228, 255 };

    const int w = src->width;
    const int h = src->height;

    for (int y = 0; y < h; y++) {
        int cy = y / cell;
        int sx_y = clamp_int(cy * cell + cell / 2, 0, h - 1);

        for (int x = 0; x < w; x++) {
            int cx = x / cell;
            int sx_x = clamp_int(cx * cell + cell / 2, 0, w - 1);

            /* Sample cell brightness at cell center */
            size_t sidx = pixel_index(src, sx_x, sx_y);
            float lum = rgb_luminance(src->data[sidx + 0],
                                      src->data[sidx + 1],
                                      src->data[sidx + 2]);
            float darkness = clamp_float(1.0f - lum, 0.0f, 1.0f);

            /* Jittered dot center inside the cell */
            float jx = (hash_float(cx, cy) - 0.5f) * (float)(cell * 0.45f);
            float jy = (hash_float(cx + 131, cy + 977) - 0.5f) * (float)(cell * 0.45f);
            float center_x = (float)(cx * cell) + (float)cell * 0.5f + jx;
            float center_y = (float)(cy * cell) + (float)cell * 0.5f + jy;

            float dx = (float)x - center_x;
            float dy = (float)y - center_y;
            float dist = sqrtf(dx * dx + dy * dy);

            /* Radius proportional to sqrt(darkness) for linear ink coverage */
            float radius = sqrtf(darkness) * ((float)cell * 0.62f);

            /* Soft anti-aliased dot edge */
            float t = clamp_float((radius - dist + 0.5f), 0.0f, 1.0f);
            Color c = color_lerp(paper, ink, t);

            size_t idx = pixel_index(src, x, y);
            dst->data[idx + 0] = c.r;
            dst->data[idx + 1] = c.g;
            dst->data[idx + 2] = c.b;
            dst->data[idx + 3] = src->data[idx + 3];
        }
    }

    return 0;
}
