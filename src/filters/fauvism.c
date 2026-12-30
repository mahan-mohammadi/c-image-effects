#include "filters.h"
#include "color.h"

#include <math.h>

/**
 * Fauvism Effect: Bold, unnatural, hyper-saturated painterly color.
 *
 * Concept:
 *   Inspired by Henri Matisse and the Fauves ("wild beasts"), this filter
 *   replaces restrained natural tones with exuberant, high-saturation hues:
 *   1. Convert RGB to HSL.
 *   2. Rotate hue moderately based on luminance so shadows swing toward cool
 *      blues/violets and highlights burst toward warm oranges/yellows.
 *   3. Strongly boost saturation and contrast for fearless graphic color.
 */
int apply_fauvism(const Image *src, Image *dst)
{
    if (!src || !dst || !src->data) return 0;
    if (!image_alloc_like(src, dst)) return 0;

    const int w = src->width;
    const int h = src->height;

    int y;
#ifdef _OPENMP
#pragma omp parallel for schedule(static)
#endif
    for (y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            uint8_t px[4];
            image_get_pixel(src, x, y, px);

            float r = (float)px[0] / 255.0f;
            float g = (float)px[1] / 255.0f;
            float b = (float)px[2] / 255.0f;

            /* RGB -> HSL */
            float cmax = r > g ? (r > b ? r : b) : (g > b ? g : b);
            float cmin = r < g ? (r < b ? r : b) : (g < b ? g : b);
            float delta = cmax - cmin;
            float lum = 0.5f * (cmax + cmin);

            float hue = 0.0f;
            float sat = 0.0f;
            if (delta > 1e-5f) {
                sat = delta / (1.0f - fabsf(2.0f * lum - 1.0f));
                if (cmax == r) {
                    hue = fmodf((g - b) / delta, 6.0f);
                } else if (cmax == g) {
                    hue = ((b - r) / delta) + 2.0f;
                } else {
                    hue = ((r - g) / delta) + 4.0f;
                }
                if (hue < 0.0f) hue += 6.0f;
            }

            /* Push hues boldly based on perceived luminance. */
            float pl = rgb_luminance(px[0], px[1], px[2]);
            hue = fmodf(hue + (pl - 0.5f) * 1.6f + 6.0f, 6.0f);

            /* Amplify saturation dramatically for wild Fauvist energy. */
            sat = clamp_float(sat * 1.85f + 0.18f, 0.0f, 1.0f);

            /* Bold S-curve contrast on luminance. */
            lum = clamp_float((lum - 0.5f) * 1.25f + 0.5f, 0.0f, 1.0f);

            /* HSL -> RGB */
            float c = (1.0f - fabsf(2.0f * lum - 1.0f)) * sat;
            float xval = c * (1.0f - fabsf(fmodf(hue, 2.0f) - 1.0f));
            float m = lum - 0.5f * c;

            float nr = 0.0f, ng = 0.0f, nb = 0.0f;
            if (hue < 1.0f)      { nr = c;    ng = xval; nb = 0.0f; }
            else if (hue < 2.0f) { nr = xval; ng = c;    nb = 0.0f; }
            else if (hue < 3.0f) { nr = 0.0f; ng = c;    nb = xval; }
            else if (hue < 4.0f) { nr = 0.0f; ng = xval; nb = c;    }
            else if (hue < 5.0f) { nr = xval; ng = 0.0f; nb = c;    }
            else                 { nr = c;    ng = 0.0f; nb = xval; }

            uint8_t out[4];
            out[0] = to_u8((nr + m) * 255.0f);
            out[1] = to_u8((ng + m) * 255.0f);
            out[2] = to_u8((nb + m) * 255.0f);
            out[3] = px[3];
            image_set_pixel(dst, x, y, out);
        }
    }

    return 1;
}
