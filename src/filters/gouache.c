#include "filters.h"
#include "color.h"

#include <math.h>

/**
 * Gouache Effect: Opaque, matte, flat-toned paint with crisp soft edges.
 *
 * Concept:
 *   Unlike translucent watercolor, gouache dries to a velvety, opaque matte
 *   finish with limited tonal steps. This filter approximates gouache by:
 *   1. Applying a compact bilateral-like neighborhood smooth so flat color
 *      areas become uniform while strong edges stay intact.
 *   2. Gently quantizing brightness and reducing extreme saturation slightly
 *      for that chalky, matte pigment character.
 *   3. Subtle matte lift in the shadows (black point raised slightly).
 */
int apply_gouache(const Image *src, Image *dst)
{
    if (!src || !dst || !src->data) return 0;
    if (!image_alloc_like(src, dst)) return 0;

    const int w = src->width;
    const int h = src->height;
    const int radius = 2;
    const float sigma_color = 32.0f;
    const float inv_2sc2 = 1.0f / (2.0f * sigma_color * sigma_color);

    int y;
#ifdef _OPENMP
#pragma omp parallel for schedule(static)
#endif
    for (y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            uint8_t center[4];
            image_get_pixel(src, x, y, center);

            float sr = 0.0f, sg = 0.0f, sb = 0.0f;
            float wsum = 0.0f;

            /* Edge-preserving neighborhood average (simplified bilateral). */
            for (int ky = -radius; ky <= radius; ky++) {
                for (int kx = -radius; kx <= radius; kx++) {
                    uint8_t nb[4];
                    image_get_pixel(src, x + kx, y + ky, nb);

                    float dr = (float)nb[0] - (float)center[0];
                    float dg = (float)nb[1] - (float)center[1];
                    float db = (float)nb[2] - (float)center[2];
                    float dist2 = dr * dr + dg * dg + db * db;

                    float weight = expf(-dist2 * inv_2sc2);
                    sr += (float)nb[0] * weight;
                    sg += (float)nb[1] * weight;
                    sb += (float)nb[2] * weight;
                    wsum += weight;
                }
            }

            float r = sr / wsum;
            float g = sg / wsum;
            float b = sb / wsum;

            /* Soft posterization to create opaque flat gouache shapes. */
            const float bands = 9.0f;
            r = floorf(r / 255.0f * bands + 0.5f) / bands * 255.0f;
            g = floorf(g / 255.0f * bands + 0.5f) / bands * 255.0f;
            b = floorf(b / 255.0f * bands + 0.5f) / bands * 255.0f;

            /* Matte chalky lift: raise dark tones slightly and compress range. */
            float lum = rgb_luminance(to_u8(r), to_u8(g), to_u8(b)) * 255.0f;
            const float sat = 0.88f;
            r = (lum + (r - lum) * sat) * 0.90f + 16.0f;
            g = (lum + (g - lum) * sat) * 0.90f + 16.0f;
            b = (lum + (b - lum) * sat) * 0.90f + 15.0f;

            uint8_t out[4];
            out[0] = to_u8(r);
            out[1] = to_u8(g);
            out[2] = to_u8(b);
            out[3] = center[3];
            image_set_pixel(dst, x, y, out);
        }
    }

    return 1;
}
