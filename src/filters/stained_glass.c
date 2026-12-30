#include "filters.h"
#include "image.h"
#include "color.h"

#include <math.h>
#include <stdint.h>
#include <stdlib.h>

/* Deterministic integer hash in [0, 1) for reproducible cell jitter. */
static float cell_hash(int cx, int cy, int salt)
{
    uint32_t h = (uint32_t)cx * 374761393u
               + (uint32_t)cy * 668265263u
               + (uint32_t)salt * 1442695041u;
    h = (h ^ (h >> 13)) * 1274126177u;
    h ^= (h >> 16);
    return (float)(h & 0x00FFFFFFu) / 16777216.0f;
}

/**
 * Stained Glass Filter
 *
 * How it works:
 * 1. Divide the image plane into a coarse grid of cells and place one
 *    deterministically jittered seed point inside each cell.
 * 2. For every pixel, find the two closest seed points (Voronoi diagram):
 *    d1 is the distance to the nearest seed, and d2 is the distance to
 *    the second-nearest seed.
 * 3. Pixels belonging to each Voronoi cell are filled with the average color
 *    of that cell, giving a flat, translucent glass pane appearance.
 * 4. Where (d2 - d1) is very small, the pixel sits near a cell boundary, so
 *    we draw a dark lead came border.
 */
int apply_stained_glass(const Image *src, Image *dst)
{
    if (!src || !dst || !src->data) {
        return -1;
    }
    if (image_alloc_like(src, dst) != 0) {
        return -1;
    }

    const int w = src->width;
    const int h = src->height;
    const int cell_size = 20;
    const int grid_w = (w + cell_size - 1) / cell_size;
    const int grid_h = (h + cell_size - 1) / cell_size;
    const size_t num_cells = (size_t)grid_w * (size_t)grid_h;

    float *seed_x = (float *)malloc(num_cells * sizeof(float));
    float *seed_y = (float *)malloc(num_cells * sizeof(float));
    double *sum_r = (double *)calloc(num_cells, sizeof(double));
    double *sum_g = (double *)calloc(num_cells, sizeof(double));
    double *sum_b = (double *)calloc(num_cells, sizeof(double));
    double *sum_a = (double *)calloc(num_cells, sizeof(double));
    size_t *counts = (size_t *)calloc(num_cells, sizeof(size_t));
    size_t *nearest_id = (size_t *)malloc((size_t)w * (size_t)h * sizeof(size_t));
    uint8_t *is_border = (uint8_t *)calloc((size_t)w * (size_t)h, sizeof(uint8_t));

    if (!seed_x || !seed_y || !sum_r || !sum_g || !sum_b ||
        !sum_a || !counts || !nearest_id || !is_border) {
        free(seed_x);
        free(seed_y);
        free(sum_r);
        free(sum_g);
        free(sum_b);
        free(sum_a);
        free(counts);
        free(nearest_id);
        free(is_border);
        return -1;
    }

    for (int gy = 0; gy < grid_h; gy++) {
        for (int gx = 0; gx < grid_w; gx++) {
            size_t id = (size_t)gy * (size_t)grid_w + (size_t)gx;
            float ox = 0.15f + 0.70f * cell_hash(gx, gy, 1);
            float oy = 0.15f + 0.70f * cell_hash(gx, gy, 2);
            seed_x[id] = (float)(gx * cell_size) + ox * (float)cell_size;
            seed_y[id] = (float)(gy * cell_size) + oy * (float)cell_size;
        }
    }

    /* Assign each pixel to its nearest Voronoi cell and detect lead borders. */
    const float border_thresh = 1.6f;
    for (int y = 0; y < h; y++) {
        int cy = y / cell_size;
        for (int x = 0; x < w; x++) {
            int cx = x / cell_size;
            float d1 = 1e30f;
            float d2 = 1e30f;
            size_t best_id = 0;

            for (int ny = cy - 1; ny <= cy + 1; ny++) {
                if (ny < 0 || ny >= grid_h) continue;
                for (int nx = cx - 1; nx <= cx + 1; nx++) {
                    if (nx < 0 || nx >= grid_w) continue;
                    size_t id = (size_t)ny * (size_t)grid_w + (size_t)nx;
                    float dx = (float)x - seed_x[id];
                    float dy = (float)y - seed_y[id];
                    float dist = sqrtf(dx * dx + dy * dy);
                    if (dist < d1) {
                        d2 = d1;
                        d1 = dist;
                        best_id = id;
                    } else if (dist < d2) {
                        d2 = dist;
                    }
                }
            }

            size_t pidx = (size_t)y * (size_t)w + (size_t)x;
            nearest_id[pidx] = best_id;
            if ((d2 - d1) < border_thresh) {
                is_border[pidx] = 1;
            }

            uint8_t px[4];
            image_get_pixel(src, x, y, px);
            sum_r[best_id] += (double)px[0];
            sum_g[best_id] += (double)px[1];
            sum_b[best_id] += (double)px[2];
            sum_a[best_id] += (double)px[3];
            counts[best_id]++;
        }
    }

    const uint8_t lead[4] = { 22, 22, 26, 255 };
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            size_t pidx = (size_t)y * (size_t)w + (size_t)x;
            if (is_border[pidx]) {
                image_set_pixel(dst, x, y, lead);
            } else {
                size_t id = nearest_id[pidx];
                double inv = counts[id] > 0 ? 1.0 / (double)counts[id] : 0.0;
                uint8_t out[4];
                out[0] = to_u8((float)(sum_r[id] * inv));
                out[1] = to_u8((float)(sum_g[id] * inv));
                out[2] = to_u8((float)(sum_b[id] * inv));
                out[3] = to_u8((float)(sum_a[id] * inv));
                image_set_pixel(dst, x, y, out);
            }
        }
    }

    free(seed_x);
    free(seed_y);
    free(sum_r);
    free(sum_g);
    free(sum_b);
    free(sum_a);
    free(counts);
    free(nearest_id);
    free(is_border);
    return 0;
}
