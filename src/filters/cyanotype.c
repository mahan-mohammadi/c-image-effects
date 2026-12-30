#include "image.h"
#include "color.h"

#include <math.h>

/**
 * Cyanotype (Prussian blue blueprint) photographic process.
 *
 * Invented by Sir John Herschel in 1842, cyanotype coats paper with iron
 * salts that turn deep Prussian blue when exposed to UV light and washed.
 * Highlights remain warm off-white paper, midtones shift to rich cobalt blue,
 * and shadows sink into deep indigo-blue.
 */
int apply_cyanotype(const Image *src, Image *dst)
{
    if (!src || !src->data || !dst) return 0;
    if (!image_alloc_like(src, dst)) return 0;

    int w = src->width;
    int h = src->height;
    int ch = src->channels;

    const Color shadow = { 12,  32,  74, 255 };   /* Deep Prussian blue */
    const Color mid    = { 38, 108, 168, 255 };   /* Classic cyanotype blue */
    const Color paper  = { 242, 240, 232, 255 };  /* Warm cotton rag paper */

    int y;
#ifdef _OPENMP
#pragma omp parallel for schedule(static)
#endif
    for (y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            size_t idx = ((size_t)y * (size_t)w + (size_t)x) * (size_t)ch;
            float lum = rgb_luminance(src->data[idx + 0], src->data[idx + 1], src->data[idx + 2]);

            /* Gentle S-curve contrast characteristic of iron-salt prints */
            float t = lum * lum * (3.0f - 2.0f * lum);

            /* Subtle paper grain using a cheap deterministic hash */
            uint32_t hash = (uint32_t)(x * 374761393 + y * 668265263);
            hash = (hash ^ (hash >> 13)) * 1274126177u;
            float grain = ((float)(hash & 0xFFu) / 255.0f - 0.5f) * 0.045f;
            t = clamp_float(t + grain, 0.0f, 1.0f);

            Color c;
            if (t < 0.55f) {
                c = color_lerp(shadow, mid, t / 0.55f);
            } else {
                c = color_lerp(mid, paper, (t - 0.55f) / 0.45f);
            }

            dst->data[idx + 0] = c.r;
            dst->data[idx + 1] = c.g;
            dst->data[idx + 2] = c.b;
            dst->data[idx + 3] = src->data[idx + 3];
        }
    }

    return 1;
}
