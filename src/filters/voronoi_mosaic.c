#include "filters.h"
#include "color.h"

#include <math.h>
#include <stdint.h>
#include <stdlib.h>

/*
 * Voronoi Mosaic (Worley Cellular Diagram)
 *
 * Concept:
 *   Place jittered seed points on a regular grid across the image. Every pixel
 *   belongs to the Voronoi cell of its nearest seed point and inherits the
 *   average color of that cell.
 *
 * Speed:
 *   Because seeds lie on a jittered cell grid of spacing S, the nearest seed
 *   is guaranteed to be within the 3x3 neighborhood of grid cells (O(1) per
 *   pixel instead of O(N)).
 */

static uint32_t hash2d(int x, int y, uint32_t seed)
{
    uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u + seed * 1442695041u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}

static float hash01(int x, int y, uint32_t seed)
{
    return (float)(hash2d(x, y, seed) & 0x00FFFFFFu) / 16777216.0f;
}

int apply_voronoi_mosaic(const Image *src, Image *dst)
{
    if (!src || !src->data || !dst) return -1;
    if (image_alloc_like(src, dst) != 0) return -1;

    const int w = src->width;
    const int h = src->height;
    const int cell = clamp_int((w < h ? w : h) / 28, 10, 28);
    const int gw = (w + cell - 1) / cell;
    const int gh = (h + cell - 1) / cell;
    const size_t n_cells = (size_t)gw * (size_t)gh;

    float *sx = (float *)malloc(n_cells * sizeof(float));
    float *sy = (float *)malloc(n_cells * sizeof(float));
    double *sum_r = (double *)calloc(n_cells, sizeof(double));
    double *sum_g = (double *)calloc(n_cells, sizeof(double));
    double *sum_b = (double *)calloc(n_cells, sizeof(double));
    uint32_t *count = (uint32_t *)calloc(n_cells, sizeof(uint32_t));
    int *owner = (int *)malloc((size_t)w * (size_t)h * sizeof(int));

    if (!sx || !sy || !sum_r || !sum_g || !sum_b || !count || !owner) {
        free(sx); free(sy);
        free(sum_r); free(sum_g); free(sum_b);
        free(count); free(owner);
        return -1;
    }

    /* Generate one jittered seed per grid cell. */
    for (int gy = 0; gy < gh; gy++) {
        for (int gx = 0; gx < gw; gx++) {
            size_t idx = (size_t)gy * (size_t)gw + (size_t)gx;
            sx[idx] = ((float)gx + 0.15f + 0.70f * hash01(gx, gy, 1u)) * (float)cell;
            sy[idx] = ((float)gy + 0.15f + 0.70f * hash01(gx, gy, 2u)) * (float)cell;
        }
    }

    /* Pass 1: find nearest seed for each pixel and accumulate cell colors. */
    for (int y = 0; y < h; y++) {
        int gy = y / cell;
        for (int x = 0; x < w; x++) {
            int gx = x / cell;
            int best = gy * gw + gx;
            float best_d2 = 1e30f;

            for (int oy = -1; oy <= 1; oy++) {
                int ny = gy + oy;
                if (ny < 0 || ny >= gh) continue;
                for (int ox = -1; ox <= 1; ox++) {
                    int nx = gx + ox;
                    if (nx < 0 || nx >= gw) continue;
                    int ci = ny * gw + nx;
                    float dx = (float)x - sx[ci];
                    float dy = (float)y - sy[ci];
                    float d2 = dx * dx + dy * dy;
                    if (d2 < best_d2) {
                        best_d2 = d2;
                        best = ci;
                    }
                }
            }

            owner[(size_t)y * (size_t)w + (size_t)x] = best;
            uint8_t px[4];
            image_get_pixel(src, x, y, px);
            sum_r[best] += px[0];
            sum_g[best] += px[1];
            sum_b[best] += px[2];
            count[best]++;
        }
    }

    /* Pass 2: paint each pixel with its cell average and subtle border shading. */
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            size_t pidx = (size_t)y * (size_t)w + (size_t)x;
            int ci = owner[pidx];
            uint32_t cnt = count[ci] ? count[ci] : 1u;
            float r = (float)(sum_r[ci] / cnt);
            float g = (float)(sum_g[ci] / cnt);
            float b = (float)(sum_b[ci] / cnt);

            /* Darken cell boundaries slightly to emphasize Voronoi edges. */
            int is_edge = 0;
            if (x + 1 < w && owner[pidx + 1] != ci) is_edge = 1;
            if (y + 1 < h && owner[pidx + (size_t)w] != ci) is_edge = 1;
            if (is_edge) {
                r *= 0.65f;
                g *= 0.65f;
                b *= 0.65f;
            }

            uint8_t out[4] = {to_u8(r), to_u8(g), to_u8(b), 255};
            image_set_pixel(dst, x, y, out);
        }
    }

    free(sx);
    free(sy);
    free(sum_r);
    free(sum_g);
    free(sum_b);
    free(count);
    free(owner);
    return 0;
}
