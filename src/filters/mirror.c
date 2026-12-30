#include "image.h"

/**
 * Horizontal mirror (kaleidoscope symmetry) effect.
 *
 * Copies the left half of the image directly to the destination, and reflects
 * it horizontally onto the right half to create a symmetrical composition.
 */
int apply_mirror(const Image *src, Image *dst)
{
    if (!src || !dst || !src->data) return 0;
    if (!image_alloc_like(src, dst)) return 0;

    int mid = src->width / 2;

    int y;
#ifdef _OPENMP
#pragma omp parallel for schedule(static)
#endif
    for (y = 0; y < src->height; y++) {
        for (int x = 0; x < src->width; x++) {
            int sx = (x < mid) ? x : (src->width - 1 - x);
            uint8_t px[4];
            image_get_pixel(src, sx, y, px);
            image_set_pixel(dst, x, y, px);
        }
    }

    return 1;
}
