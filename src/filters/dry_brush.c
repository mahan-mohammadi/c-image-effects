#include "filters.h"
#include "color.h"

#include <math.h>
#include <stdint.h>

/**
 * Deterministic hash returning [0.0, 1.0] for bristle streak variation.
 */
static float bristle_hash(int x, int y)
{
    uint32_t h = (uint32_t)x * 1597334677u ^ (uint32_t)y * 3812015801u;
    h = (h ^ (h >> 15)) * 2246822519u;
    h = h ^ (h >> 13);
    return (float)(h & 0x00FFFFFFu) / (float)0x01000000u;
}

/**
 * Dry Brush Effect: Textured bristle streaks where paint skips across paper.
 *
 * Concept:
 *   When a nearly dry brush is dragged over rough paper, pigment catches on
 *   the raised tooth of the surface and skips across the valleys, leaving
 *   broken directional streaks. We simulate this by:
 *   1. Sampling a short directional trail (horizontal + slight diagonal) to
 *      streak the pigment along the brush path.
 *   2. Building a high-frequency bristle mask that blends between the
 *      streaked pigment and a warm off-white paper tooth color.
 */
int apply_dry_brush(const Image *src, Image *dst)
{
    if (!src || !dst || !src->data) return -1;
    if (image_alloc_like(src, dst) != 0) return -1;

    const int w = src->width;
    const int h = src->height;

    /* Warm textured paper base color revealed where the brush skips. */
    const float paper_r = 246.0f;
    const float paper_g = 240.0f;
    const float paper_b = 228.0f;

    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            uint8_t orig[4];
            image_get_pixel(src, x, y, orig);

            /* Drag color along a slight diagonal brush trail (5 taps). */
            float sr = 0.0f, sg = 0.0f, sb = 0.0f;
            for (int k = -2; k <= 2; k++) {
                uint8_t tap[4];
                image_sample_bilinear(src, (float)x + (float)k * 1.4f,
                                           (float)y + (float)k * 0.45f, tap);
                sr += (float)tap[0];
                sg += (float)tap[1];
                sb += (float)tap[2];
            }
            sr /= 5.0f;
            sg /= 5.0f;
            sb /= 5.0f;

            /* Bristle streak pattern elongated horizontally with paper tooth. */
            float streak = bristle_hash(x / 6, y);
            float tooth = 0.5f + 0.5f * sinf((float)x * 0.85f + (float)y * 0.15f);
            float lum = rgb_luminance(to_u8(sr), to_u8(sg), to_u8(sb));

            /* Darker strokes hold slightly more ink; highlights skip more. */
            float coverage = 0.72f + (1.0f - lum) * 0.25f;
            float dry_skip = streak * 0.7f + tooth * 0.3f;

            float blend = 1.0f;
            if (dry_skip > coverage) {
                blend = clamp_float(1.0f - (dry_skip - coverage) * 3.8f, 0.0f, 1.0f);
            }

            uint8_t out[4];
            out[0] = to_u8(sr * blend + paper_r * (1.0f - blend));
            out[1] = to_u8(sg * blend + paper_g * (1.0f - blend));
            out[2] = to_u8(sb * blend + paper_b * (1.0f - blend));
            out[3] = orig[3];
            image_set_pixel(dst, x, y, out);
        }
    }

    return 0;
}
