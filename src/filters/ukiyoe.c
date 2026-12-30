/**
 * ukiyoe.c - Japanese woodblock print (Ukiyo-e) effect.
 *
 * Concept & Math:
 *   Traditional ukiyo-e prints layer flat regions of mineral/plant pigments
 *   inside bold sumi-ink keyblock outlines on textured washi paper.
 *   1. Edge detection: A 3x3 Sobel operator estimates luminance gradient
 *      magnitude G = sqrt(Gx^2 + Gy^2) to locate keyblock contours.
 *   2. Palette quantization: Each pixel is mapped to the nearest color in a
 *      curated traditional palette (indigo, Prussian blue, vermilion, ochre,
 *      sage, muted rose, cream washi, and sumi ink) using squared Euclidean
 *      distance in RGB space.
 *   3. Washi paper grain: Deterministic spatial hash noise adds subtle warm
 *      fiber variation before compositing the dark ink outlines.
 */

#include "image.h"
#include "color.h"

#include <math.h>
#include <stdint.h>

static uint32_t hash2d(int x, int y)
{
    uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}

static float hash_float(int x, int y)
{
    return (float)(hash2d(x, y) & 0x00FFFFFFu) / (float)0x01000000u;
}

static float sample_lum(const Image *img, int x, int y)
{
    x = clamp_int(x, 0, img->width - 1);
    y = clamp_int(y, 0, img->height - 1);
    const uint8_t *p = &img->data[pixel_index(img, x, y)];
    return rgb_luminance(p[0], p[1], p[2]);
}

int apply_ukiyoe(const Image *src, Image *dst)
{
    if (!src || !src->data || !dst) return -1;
    if (image_alloc_like(src, dst) != 0) return -1;

    static const uint8_t palette[8][3] = {
        {  28,  32,  44 }, /* sumi indigo */
        {  38,  72, 118 }, /* Prussian blue (ai-iro) */
        { 196,  68,  48 }, /* vermilion (shu-iro) */
        { 214, 168,  84 }, /* ochre gold */
        { 104, 134,  98 }, /* sage green */
        { 186, 128, 122 }, /* muted sakura rose */
        { 238, 224, 194 }, /* warm washi cream */
        { 122, 146, 168 }  /* pale sky blue */
    };

    const int w = src->width;
    const int h = src->height;

    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            size_t idx = pixel_index(src, x, y);
            const uint8_t *sp = &src->data[idx];

            /* Sobel edge magnitude on luminance */
            float tl = sample_lum(src, x - 1, y - 1);
            float tc = sample_lum(src, x,     y - 1);
            float tr = sample_lum(src, x + 1, y - 1);
            float ml = sample_lum(src, x - 1, y);
            float mr = sample_lum(src, x + 1, y);
            float bl = sample_lum(src, x - 1, y + 1);
            float bc = sample_lum(src, x,     y + 1);
            float br = sample_lum(src, x + 1, y + 1);

            float gx = -tl + tr - 2.0f * ml + 2.0f * mr - bl + br;
            float gy = -tl - 2.0f * tc - tr + bl + 2.0f * bc + br;
            float edge = sqrtf(gx * gx + gy * gy);
            float ink = clamp_float((edge - 0.18f) * 3.8f, 0.0f, 1.0f);

            /* Nearest palette color (flat woodblock pigment) */
            int best = 0;
            int best_dist = 0x7FFFFFFF;
            for (int i = 0; i < 8; i++) {
                int dr = (int)sp[0] - (int)palette[i][0];
                int dg = (int)sp[1] - (int)palette[i][1];
                int db = (int)sp[2] - (int)palette[i][2];
                int d = dr * dr + dg * dg + db * db;
                if (d < best_dist) {
                    best_dist = d;
                    best = i;
                }
            }

            /* Blend original slightly with palette for smoother tonal continuity */
            float r = palette[best][0] * 0.78f + sp[0] * 0.22f;
            float g = palette[best][1] * 0.78f + sp[1] * 0.22f;
            float b = palette[best][2] * 0.78f + sp[2] * 0.22f;

            /* Subtle washi paper fiber texture */
            float grain = (hash_float(x, y) - 0.5f) * 14.0f;
            float fiber = sinf((float)y * 0.45f + (float)x * 0.04f) * 3.0f;
            r += grain + fiber;
            g += grain + fiber * 0.9f;
            b += grain * 0.8f;

            /* Composite sumi-ink keyblock outline */
            r = r * (1.0f - ink) + 22.0f * ink;
            g = g * (1.0f - ink) + 20.0f * ink;
            b = b * (1.0f - ink) + 24.0f * ink;

            dst->data[idx + 0] = to_u8(r);
            dst->data[idx + 1] = to_u8(g);
            dst->data[idx + 2] = to_u8(b);
            dst->data[idx + 3] = sp[3];
        }
    }

    return 0;
}
