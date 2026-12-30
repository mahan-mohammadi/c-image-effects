/**
 * risograph.c - Risograph duotone stencil print effect.
 *
 * Concept & Math:
 *   Risograph machines print one spot-color soy ink layer at a time through
 *   separate stencils. Slight mechanical misregistration between layers and
 *   stochastic grain give prints their signature look.
 *   1. Layer separation: Red-channel/warmth drives a fluorescent pink-vermilion
 *      ink layer; blue-cyan tone drives a deep teal ink layer.
 *   2. Misregistration: Each ink layer is sampled at a small pixel offset.
 *   3. Multiply blending: Translucent inks are multiplied over warm cream
 *      paper with stochastic noise simulating drum ink texture.
 */

#include "image.h"
#include "color.h"

#include <stdint.h>

static uint32_t hash2d(int x, int y)
{
    uint32_t h = (uint32_t)x * 19349663u ^ (uint32_t)y * 83492791u;
    h = (h ^ (h >> 15)) * 2246822519u;
    return h ^ (h >> 13);
}

static float hash_float(int x, int y)
{
    return (float)(hash2d(x, y) & 0x00FFFFFFu) / (float)0x01000000u;
}

int apply_risograph(const Image *src, Image *dst)
{
    if (!src || !src->data || !dst) return -1;
    if (image_alloc_like(src, dst) != 0) return -1;

    /* Warm cream paper base */
    const float paper_r = 248.0f / 255.0f;
    const float paper_g = 242.0f / 255.0f;
    const float paper_b = 228.0f / 255.0f;

    /* Spot inks: fluorescent coral-pink & teal-blue */
    const float pink_r = 242.0f / 255.0f;
    const float pink_g =  76.0f / 255.0f;
    const float pink_b = 118.0f / 255.0f;

    const float teal_r =  18.0f / 255.0f;
    const float teal_g = 128.0f / 255.0f;
    const float teal_b = 176.0f / 255.0f;

    const int w = src->width;
    const int h = src->height;

    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            /* Misregistered sampling offsets */
            int px = clamp_int(x - 3, 0, w - 1);
            int py = clamp_int(y - 2, 0, h - 1);
            int tx = clamp_int(x + 3, 0, w - 1);
            int ty = clamp_int(y + 2, 0, h - 1);

            const uint8_t *p1 = &src->data[pixel_index(src, px, py)];
            const uint8_t *p2 = &src->data[pixel_index(src, tx, ty)];

            float grain1 = (hash_float(x, y) - 0.5f) * 0.16f;
            float grain2 = (hash_float(x + 53, y + 97) - 0.5f) * 0.16f;

            /* Ink coverage in [0, 1] */
            float ink_pink = clamp_float(1.0f - (p1[0] * 0.65f + p1[1] * 0.35f) / 255.0f + grain1, 0.0f, 1.0f);
            float ink_teal = clamp_float(1.0f - (p2[2] * 0.55f + p2[1] * 0.45f) / 255.0f + grain2, 0.0f, 1.0f);

            /* Multiply translucent inks over paper */
            float l1_r = 1.0f - ink_pink * (1.0f - pink_r);
            float l1_g = 1.0f - ink_pink * (1.0f - pink_g);
            float l1_b = 1.0f - ink_pink * (1.0f - pink_b);

            float l2_r = 1.0f - ink_teal * (1.0f - teal_r);
            float l2_g = 1.0f - ink_teal * (1.0f - teal_g);
            float l2_b = 1.0f - ink_teal * (1.0f - teal_b);

            float r = paper_r * l1_r * l2_r * 255.0f;
            float g = paper_g * l1_g * l2_g * 255.0f;
            float b = paper_b * l1_b * l2_b * 255.0f;

            size_t idx = pixel_index(src, x, y);
            dst->data[idx + 0] = to_u8(r);
            dst->data[idx + 1] = to_u8(g);
            dst->data[idx + 2] = to_u8(b);
            dst->data[idx + 3] = src->data[idx + 3];
        }
    }

    return 0;
}
