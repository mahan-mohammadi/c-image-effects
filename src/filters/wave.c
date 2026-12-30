#include "image.h"
#include <math.h>

/**
 * Sinusoidal wave distortion effect.
 *
 * Gives the image a rippling "underwater" appearance by displacing each
 * pixel's source lookup coordinate along both axes using sine waves.
 * Bilinear interpolation keeps the resulting curved lines smooth instead of
 * blocky.
 */
int apply_wave(const Image *src, Image *dst)
{
    if (!src || !dst || !src->data) return 0;
    if (!image_alloc_like(src, dst)) return 0;

    int min_dim = (src->width < src->height) ? src->width : src->height;
    float amplitude = fmaxf(4.0f, (float)min_dim * 0.02f);

    /* Wave frequencies in radians per pixel. */
    const float freq_y = 0.06f;
    const float freq_x = 0.045f;

    int y;
#ifdef _OPENMP
#pragma omp parallel for schedule(static)
#endif
    for (y = 0; y < src->height; y++) {
        float offset_x = amplitude * sinf((float)y * freq_y);
        for (int x = 0; x < src->width; x++) {
            float offset_y = (amplitude * 0.5f) * sinf((float)x * freq_x);

            uint8_t out[4];
            image_sample_bilinear(src, (float)x + offset_x, (float)y + offset_y, out);
            image_set_pixel(dst, x, y, out);
        }
    }

    return 1;
}
