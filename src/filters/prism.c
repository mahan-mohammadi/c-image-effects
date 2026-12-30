#include "image.h"
#include "color.h"

#include <math.h>

/**
 * Optical prism dispersion effect.
 *
 * Glass prisms refract different wavelengths of light by different angles
 * (chromatic dispersion): red bends least, blue bends most. We model this
 * radially from the image center with a slight diagonal prism axis and a
 * multi-band ghost reflection for a crystalline lens-prism look.
 */
int apply_prism(const Image *src, Image *dst)
{
    if (!src || !src->data || !dst) return 0;
    if (!image_alloc_like(src, dst)) return 0;

    int w = src->width;
    int h = src->height;
    int ch = src->channels;
    float cx = (float)(w - 1) * 0.5f;
    float cy = (float)(h - 1) * 0.5f;
    float max_r = sqrtf(cx * cx + cy * cy);
    if (max_r < 1.0f) max_r = 1.0f;

    float base_shift = (float)(w < h ? w : h) * 0.018f;

    int y;
#ifdef _OPENMP
#pragma omp parallel for schedule(static)
#endif
    for (y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            float dx = (float)x - cx;
            float dy = (float)y - cy;
            float dist = sqrtf(dx * dx + dy * dy) / max_r;
            /* Dispersion grows stronger toward the edges of the frame */
            float strength = dist * dist * base_shift;
            float nx = (dist > 1e-4f) ? (dx / (dist * max_r)) : 1.0f;
            float ny = (dist > 1e-4f) ? (dy / (dist * max_r)) : 0.0f;

            /* Slight diagonal prism bias */
            float ax = nx * 0.7f + 0.3f;
            float ay = ny * 0.7f - 0.15f;

            uint8_t pr[4], pg[4], pb[4], ghost[4];
            image_sample_bilinear(src, (float)x - ax * strength * 1.4f, (float)y - ay * strength * 1.4f, pr);
            image_sample_bilinear(src, (float)x, (float)y, pg);
            image_sample_bilinear(src, (float)x + ax * strength * 1.4f, (float)y + ay * strength * 1.4f, pb);

            /* Subtle internal prism reflection */
            image_sample_bilinear(src, (float)x + ax * strength * 2.8f, (float)y - ay * strength * 2.2f, ghost);

            size_t idx = ((size_t)y * (size_t)w + (size_t)x) * (size_t)ch;
            float r = (float)pr[0] * 0.88f + (float)ghost[0] * 0.14f;
            float g = (float)pg[1] * 0.90f + (float)ghost[1] * 0.10f;
            float b = (float)pb[2] * 0.88f + (float)ghost[2] * 0.16f;

            dst->data[idx + 0] = to_u8(r);
            dst->data[idx + 1] = to_u8(g);
            dst->data[idx + 2] = to_u8(b);
            dst->data[idx + 3] = src->data[idx + 3];
        }
    }

    return 1;
}
