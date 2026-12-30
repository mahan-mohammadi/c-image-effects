/**
 * linocut.c - Relief linocut print effect.
 *
 * Concept & Math:
 *   In linocut printing, gouges are carved away from a linoleum block so only
 *   the raised surface carries ink onto paper. Midtones are represented by
 *   varying the width and spacing of carved parallel grooves.
 *   1. Contrast shaping: Luminance is stretched via a smooth S-curve.
 *   2. Carving field: A diagonal sinusoidal wave modulated by gentle spatial
 *      noise mimics hand-gouged chisel marks.
 *   3. Thresholding: Comparing luminance against the carving field yields
 *      bold black ink vs. warm cream paper with a narrow anti-aliased edge.
 */

#include "image.h"
#include "color.h"

#include <math.h>
#include <stdint.h>

static uint32_t hash2d(int x, int y)
{
    uint32_t h = (uint32_t)x * 1597334677u + (uint32_t)y * 3812015801u;
    h = (h ^ (h >> 15)) * 2246822519u;
    return h ^ (h >> 13);
}

static float hash_float(int x, int y)
{
    return (float)(hash2d(x, y) & 0x00FFFFFFu) / (float)0x01000000u;
}

int apply_linocut(const Image *src, Image *dst)
{
    if (!src || !src->data || !dst) return -1;
    if (image_alloc_like(src, dst) != 0) return -1;

    const Color ink   = {  20,  18,  22, 255 };
    const Color paper = { 242, 234, 214, 255 };

    const int w = src->width;
    const int h = src->height;

    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            size_t idx = pixel_index(src, x, y);
            const uint8_t *sp = &src->data[idx];

            float lum = rgb_luminance(sp[0], sp[1], sp[2]);

            /* Smooth contrast S-curve */
            lum = clamp_float(lum, 0.0f, 1.0f);
            float shaped = lum * lum * (3.0f - 2.0f * lum);

            /* Diagonal carved groove pattern with subtle hand-cut wobble */
            float wobble = sinf((float)x * 0.03f) * 2.5f + cosf((float)y * 0.035f) * 2.0f;
            float coord = ((float)x * 0.72f + (float)y * 0.69f + wobble) * 0.62f;
            float groove = 0.5f + 0.5f * sinf(coord);

            /* Tiny surface speckle from ink roller */
            float noise = (hash_float(x, y) - 0.5f) * 0.14f;
            float threshold = 0.28f + 0.44f * groove + noise;

            /* Soft transition band so curves look printed rather than jagged */
            float t = clamp_float((shaped - threshold + 0.08f) / 0.16f, 0.0f, 1.0f);
            Color c = color_lerp(ink, paper, t);

            dst->data[idx + 0] = c.r;
            dst->data[idx + 1] = c.g;
            dst->data[idx + 2] = c.b;
            dst->data[idx + 3] = sp[3];
        }
    }

    return 0;
}
