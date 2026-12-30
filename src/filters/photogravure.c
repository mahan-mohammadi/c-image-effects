#include "image.h"
#include "color.h"

#include <math.h>

/**
 * Photogravure intaglio print effect.
 *
 * Photogravure etches a continuous-tone photograph into a copper plate dusted
 * with fine rosin grain. Ink settles into the etched pits and transfers onto
 * warm cotton paper, giving deep velvety shadows, rich sepia-charcoal ink,
 * and a delicate aquatint texture.
 */
int apply_photogravure(const Image *src, Image *dst)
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

    const Color ink   = { 34,  27,  23, 255 };    /* Warm charcoal-sepia ink */
    const Color mid   = { 128, 108,  88, 255 };   /* Soft umber midtone */
    const Color paper = { 238, 229, 210, 255 };   /* Cream intaglio paper */

    int y;
#ifdef _OPENMP
#pragma omp parallel for schedule(static)
#endif
    for (y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            size_t idx = ((size_t)y * (size_t)w + (size_t)x) * (size_t)ch;
            float lum = rgb_luminance(src->data[idx + 0], src->data[idx + 1], src->data[idx + 2]);

            /* Gamma lift in shadows + slight plate contrast */
            float t = powf(clamp_float(lum, 0.0f, 1.0f), 0.92f);
            t = t * t * (3.0f - 2.0f * t);

            /* Fine aquatint rosin grain */
            uint32_t hash = (uint32_t)(x * 1597334677u ^ y * 3812015801u);
            hash = (hash ^ (hash >> 15)) * 2246822519u;
            float grain = ((float)(hash & 0xFFu) / 255.0f - 0.5f) * 0.065f;
            t = clamp_float(t + grain, 0.0f, 1.0f);

            /* Subtle plate-edge darkening */
            float dx = (float)x - cx;
            float dy = (float)y - cy;
            float r = sqrtf(dx * dx + dy * dy) / max_r;
            float vig = 1.0f - 0.22f * r * r;
            t = clamp_float(t * vig, 0.0f, 1.0f);

            Color c;
            if (t < 0.5f) {
                c = color_lerp(ink, mid, t * 2.0f);
            } else {
                c = color_lerp(mid, paper, (t - 0.5f) * 2.0f);
            }

            dst->data[idx + 0] = c.r;
            dst->data[idx + 1] = c.g;
            dst->data[idx + 2] = c.b;
            dst->data[idx + 3] = src->data[idx + 3];
        }
    }

    return 1;
}
