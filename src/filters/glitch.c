/**
 * Glitch Filter
 *
 * Creates a digital corruption aesthetic using deterministic horizontal
 * band shifts combined with RGB channel separation.
 */
#include "filters.h"

int apply_glitch(const Image *src, Image *dst)
{
    if (!image_alloc_like(src, dst))
        return 0;

    int y;
#ifdef _OPENMP
#pragma omp parallel for schedule(static)
#endif
    for (y = 0; y < src->height; ++y) {
        int band = y / 18;
        int shift = 0;
        if ((band * 31 + 7) % 5 == 0)
            shift = ((band % 2 == 0) ? 1 : -1) * 18;

        for (int x = 0; x < src->width; ++x) {
            uint8_t pr[4], pg[4], pb[4];
            image_get_pixel(src, x + shift + 6, y, pr);
            image_get_pixel(src, x + shift,     y, pg);
            image_get_pixel(src, x + shift - 6, y, pb);

            uint8_t out[4] = { pr[0], pg[1], pb[2], pg[3] };
            image_set_pixel(dst, x, y, out);
        }
    }

    return 1;
}
