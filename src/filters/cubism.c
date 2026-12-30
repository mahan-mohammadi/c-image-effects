#include "filters.h"
#include "color.h"

#include <math.h>
#include <stdint.h>

/**
 * Deterministic 2D integer hash returning a value in [0.0, 1.0].
 * Used to give each cubist facet a repeatable offset and tilt without rand().
 */
static float hash2f(int ix, int iy, uint32_t seed)
{
    uint32_t h = (uint32_t)ix * 374761393u
               + (uint32_t)iy * 668265263u
               + seed * 1442695041u;
    h = (h ^ (h >> 13)) * 1274126177u;
    h = h ^ (h >> 16);
    return (float)(h & 0x00FFFFFFu) / (float)0x01000000u;
}

/**
 * Cubism Effect: Fragmented geometric planes with shifted viewpoints.
 *
 * Concept:
 *   Analytic Cubism breaks a subject into angular overlapping facets, each
 *   viewed from a slightly displaced angle and shaded independently.
 *   We divide the canvas into a jittered Voronoi-like grid of cells: for
 *   each pixel we find its nearest facet seed, then sample the source image
 *   with a per-facet translation and subtle brightness shift. Facet borders
 *   are darkened slightly to emphasize the fractured geometric planes.
 */
int apply_cubism(const Image *src, Image *dst)
{
    if (!src || !dst || !src->data) return -1;
    if (image_alloc_like(src, dst) != 0) return -1;

    const int w = src->width;
    const int h = src->height;
    const float cell_size = 24.0f;

    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            int gx = (int)floorf((float)x / cell_size);
            int gy = (int)floorf((float)y / cell_size);

            float best_d1 = 1e9f;
            float best_d2 = 1e9f;
            int best_cx = gx;
            int best_cy = gy;

            /* Search the 3x3 neighborhood of grid cells for nearest seeds. */
            for (int ny = -1; ny <= 1; ny++) {
                for (int nx = -1; nx <= 1; nx++) {
                    int cx = gx + nx;
                    int cy = gy + ny;
                    float sx = ((float)cx + 0.15f + 0.70f * hash2f(cx, cy, 1u)) * cell_size;
                    float sy = ((float)cy + 0.15f + 0.70f * hash2f(cx, cy, 2u)) * cell_size;

                    float dx = (float)x - sx;
                    float dy = (float)y - sy;
                    /* Mix Manhattan and Euclidean distance for more angular facets. */
                    float dist = 0.6f * (fabsf(dx) + fabsf(dy))
                               + 0.4f * sqrtf(dx * dx + dy * dy);

                    if (dist < best_d1) {
                        best_d2 = best_d1;
                        best_d1 = dist;
                        best_cx = cx;
                        best_cy = cy;
                    } else if (dist < best_d2) {
                        best_d2 = dist;
                    }
                }
            }

            /* Each facet samples from a slightly shifted viewpoint. */
            float ox = (hash2f(best_cx, best_cy, 3u) - 0.5f) * 14.0f;
            float oy = (hash2f(best_cx, best_cy, 4u) - 0.5f) * 14.0f;
            float shade = 0.84f + 0.30f * hash2f(best_cx, best_cy, 5u);

            uint8_t sampled[4];
            image_sample_bilinear(src, (float)x + ox, (float)y + oy, sampled);

            /* Subtle dark seam along facet boundaries. */
            float edge = best_d2 - best_d1;
            if (edge < 1.6f) {
                shade *= 0.62f;
            }

            uint8_t orig[4];
            image_get_pixel(src, x, y, orig);

            uint8_t out[4];
            out[0] = to_u8((float)sampled[0] * shade);
            out[1] = to_u8((float)sampled[1] * shade);
            out[2] = to_u8((float)sampled[2] * shade);
            out[3] = orig[3];
            image_set_pixel(dst, x, y, out);
        }
    }

    return 0;
}
