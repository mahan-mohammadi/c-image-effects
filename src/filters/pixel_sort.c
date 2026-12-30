#include "image.h"
#include "color.h"

#include <stdint.h>
#include <stdlib.h>

/*
 * Pixel Sorting Effect
 * --------------------
 * Concept: Within each horizontal row, identify contiguous spans of pixels
 * whose Rec. 709 luminance falls between low and high thresholds. Each span
 * is sorted in ascending order of luminance using qsort, producing the
 * signature melting/streaking glitch aesthetic while leaving dark shadows
 * and bright highlights anchored.
 */

typedef struct {
    uint8_t r, g, b, a;
    float lum;
} SortPixel;

static int cmp_sort_pixel(const void *a, const void *b)
{
    const SortPixel *pa = (const SortPixel *)a;
    const SortPixel *pb = (const SortPixel *)b;
    if (pa->lum < pb->lum) return -1;
    if (pa->lum > pb->lum) return 1;
    return 0;
}

int apply_pixel_sort(const Image *src, Image *dst)
{
    if (!src || !src->data || !dst) return -1;
    if (image_alloc_like(src, dst) != 0) return -1;

    const int w = src->width;
    const int h = src->height;
    const float lo_thresh = 0.22f;
    const float hi_thresh = 0.85f;

    SortPixel *row = (SortPixel *)malloc((size_t)w * sizeof(SortPixel));
    if (!row) return -1;

    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            uint8_t px[4];
            image_get_pixel(src, x, y, px);
            row[x].r = px[0];
            row[x].g = px[1];
            row[x].b = px[2];
            row[x].a = px[3];
            row[x].lum = rgb_luminance(px[0], px[1], px[2]);
        }

        int x = 0;
        while (x < w) {
            /* Skip pixels outside the sortable luminance range */
            while (x < w && (row[x].lum < lo_thresh || row[x].lum > hi_thresh)) {
                ++x;
            }
            int start = x;
            while (x < w && row[x].lum >= lo_thresh && row[x].lum <= hi_thresh) {
                ++x;
            }
            int len = x - start;
            if (len > 1) {
                qsort(row + start, (size_t)len, sizeof(SortPixel), cmp_sort_pixel);
            }
        }

        for (int i = 0; i < w; ++i) {
            uint8_t px[4] = { row[i].r, row[i].g, row[i].b, row[i].a };
            image_set_pixel(dst, i, y, px);
        }
    }

    free(row);
    return 0;
}
