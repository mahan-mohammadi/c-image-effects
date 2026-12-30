/**
 * Sepia Filter
 *
 * Applies the classic warm brown-tone matrix transformation
 * used to mimic vintage film photographs.
 */
#include "filters.h"

int apply_sepia(const Image *src, Image *dst)
{
    if (!image_alloc_like(src, dst))
        return 0;

    size_t total = (size_t)src->width * (size_t)src->height * (size_t)src->channels;
    for (size_t i = 0; i < total; i += (size_t)src->channels) {
        float r = (float)src->data[i + 0];
        float g = (float)src->data[i + 1];
        float b = (float)src->data[i + 2];

        dst->data[i + 0] = to_u8(0.393f * r + 0.769f * g + 0.189f * b);
        dst->data[i + 1] = to_u8(0.349f * r + 0.686f * g + 0.168f * b);
        dst->data[i + 2] = to_u8(0.272f * r + 0.534f * g + 0.131f * b);
        if (src->channels >= 4)
            dst->data[i + 3] = src->data[i + 3];
    }

    return 1;
}
