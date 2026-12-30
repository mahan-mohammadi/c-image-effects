/**
 * Posterize Filter
 *
 * Reduces the number of distinct intensity levels per channel,
 * producing flat bands of color similar to silkscreen posters.
 */
#include "filters.h"

int apply_posterize(const Image *src, Image *dst)
{
    if (!image_alloc_like(src, dst))
        return 0;

    const float levels = 4.0f;
    size_t total = (size_t)src->width * (size_t)src->height * (size_t)src->channels;

    for (size_t i = 0; i < total; i += (size_t)src->channels) {
        for (int c = 0; c < 3; ++c) {
            float norm = (float)src->data[i + c] / 255.0f;
            float quant = (float)(int)(norm * (levels - 1.0f) + 0.5f) / (levels - 1.0f);
            dst->data[i + c] = to_u8(quant * 255.0f);
        }
        if (src->channels >= 4)
            dst->data[i + 3] = src->data[i + 3];
    }

    return 1;
}
